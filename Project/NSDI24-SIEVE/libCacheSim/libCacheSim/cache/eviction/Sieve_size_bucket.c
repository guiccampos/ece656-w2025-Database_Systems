#include "../../dataStructure/hashtable/hashtable.h"
#include "../../include/libCacheSim/cache.h"

#ifdef __cplusplus
extern "C" {
#endif

// Structure for virtual cache entries
typedef struct virtual_cache_obj {
    obj_id_t obj_id;              // Object ID
    cache_obj_t *main_obj;        // Pointer to object in main cache
    struct virtual_cache_obj *prev;
    struct virtual_cache_obj *next;
    int freq;                     // Frequency counter for Sieve algorithm
    struct virtual_cache_obj *hash_next;  // For hash table chaining
} virtual_cache_obj_t;

// Structure for each virtual cache
typedef struct {
    virtual_cache_obj_t *head;    // Most recently used
    virtual_cache_obj_t *tail;    // Least recently used
    virtual_cache_obj_t *pointer; // Clock hand for Sieve
    int64_t n_obj;               // Number of objects in this virtual cache
    virtual_cache_obj_t **obj_hash;  // Hash table for object lookup
    uint64_t hash_size;            // Size of hash table
} virtual_cache_t;

// Parameters for all virtual caches
typedef struct {
    virtual_cache_t small_cache;
    virtual_cache_t medium_cache;
    virtual_cache_t large_cache;
    size_t small_threshold;     // Objects <= this size are small
    size_t medium_threshold;    // Objects <= this size are medium, > are large
} Sieve_size_bucket_params_t;

// ***********************************************************************
// ****                   function declarations                       ****
// ***********************************************************************
static void Sieve_size_bucket_free(cache_t *cache);
static bool Sieve_size_bucket_get(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_size_bucket_find(cache_t *cache, const request_t *req,
                              const bool update_cache);
static cache_obj_t *Sieve_size_bucket_insert(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_size_bucket_to_evict(cache_t *cache, const request_t *req);
static void Sieve_size_bucket_evict(cache_t *cache, const request_t *req);
static bool Sieve_size_bucket_remove(cache_t *cache, const obj_id_t obj_id);

// Helper function to determine size category
static virtual_cache_t *get_virtual_cache(Sieve_size_bucket_params_t *params, size_t obj_size) {
    if (obj_size <= params->small_threshold)
        return &params->small_cache;
    else if (obj_size <= params->medium_threshold)
        return &params->medium_cache;
    return &params->large_cache;
}

// Initialize a virtual cache
static void init_virtual_cache(virtual_cache_t *vcache) {
    vcache->head = NULL;
    vcache->tail = NULL;
    vcache->pointer = NULL;
    vcache->n_obj = 0;
    vcache->hash_size = 12262537;  // Unique objects in meta_reag trace
    vcache->obj_hash = calloc(vcache->hash_size, sizeof(virtual_cache_obj_t*));
}

// Hash function for object lookup
static uint64_t hash_obj_id(obj_id_t obj_id, uint64_t size) {
    return (uint64_t)obj_id % size;
}

// Add object to virtual cache hash table
static void add_to_hash(virtual_cache_t *vcache, virtual_cache_obj_t *vobj) {
    uint64_t hash = hash_obj_id(vobj->obj_id, vcache->hash_size);
    vobj->hash_next = vcache->obj_hash[hash];
    vcache->obj_hash[hash] = vobj;
}

// Remove object from virtual cache hash table
static void remove_from_hash(virtual_cache_t *vcache, virtual_cache_obj_t *vobj) {
    uint64_t hash = hash_obj_id(vobj->obj_id, vcache->hash_size);
    virtual_cache_obj_t *curr = vcache->obj_hash[hash];
    virtual_cache_obj_t *prev = NULL;
    
    while (curr != NULL) {
        if (curr == vobj) {
            if (prev == NULL)
                vcache->obj_hash[hash] = curr->hash_next;
            else
                prev->hash_next = curr->hash_next;
            break;
        }
        prev = curr;
        curr = curr->hash_next;
    }
}

// Find object in virtual cache
static virtual_cache_obj_t *find_virtual_obj(virtual_cache_t *vcache, obj_id_t obj_id) {
    uint64_t hash = hash_obj_id(obj_id, vcache->hash_size);
    virtual_cache_obj_t *curr = vcache->obj_hash[hash];
    
    while (curr != NULL) {
        if (curr->obj_id == obj_id)
            return curr;
        curr = curr->hash_next;
    }
    return NULL;
}

// Create a new virtual cache object
static virtual_cache_obj_t *create_virtual_obj(obj_id_t obj_id, cache_obj_t *main_obj) {
    virtual_cache_obj_t *vobj = malloc(sizeof(virtual_cache_obj_t));
    vobj->obj_id = obj_id;
    vobj->main_obj = main_obj;
    vobj->prev = NULL;
    vobj->next = NULL;
    vobj->freq = 0;
    return vobj;
}

// Add object to virtual cache
static void add_to_virtual_cache(virtual_cache_t *vcache, virtual_cache_obj_t *vobj) {
    // Add to head of virtual cache
    if (vcache->head == NULL) {
        vcache->head = vcache->tail = vobj;
    } else {
        vobj->next = vcache->head;
        vcache->head->prev = vobj;
        vcache->head = vobj;
    }
    vcache->n_obj++;
    add_to_hash(vcache, vobj);  // Add to hash table
}

// Remove object from virtual cache
static void remove_from_virtual_cache(virtual_cache_t *vcache, virtual_cache_obj_t *vobj) {
    if (vobj == vcache->pointer) {
        vcache->pointer = vobj->prev;
    }
    
    if (vobj->prev)
        vobj->prev->next = vobj->next;
    if (vobj->next)
        vobj->next->prev = vobj->prev;
    
    if (vobj == vcache->head)
        vcache->head = vobj->next;
    if (vobj == vcache->tail)
        vcache->tail = vobj->prev;
    
    remove_from_hash(vcache, vobj);  // Remove from hash table
    vcache->n_obj--;
    free(vobj);
}

// Add this helper function before Sieve_size_bucket_to_evict
static int64_t get_total_eviction_size(cache_t *cache, const request_t *req) {
    int64_t needed_size = req->obj_size;
    int64_t current_occupied = cache->get_occupied_byte(cache);
    if (current_occupied + needed_size <= cache->cache_size)
        return 0;  // No eviction needed
    return needed_size - (cache->cache_size - current_occupied);
}

/**
 * @brief initialize cache
 *
 * @param ccache_params some common cache parameters
 * @param cache_specific_params cache specific parameters, see parse_params
 * function or use -e "print" with the cachesim binary
 */

cache_t *Sieve_size_bucket_init(const common_cache_params_t ccache_params, const char *cache_specific_params) { 
    
    cache_t *cache = cache_struct_init("Sieve_size_bucket", ccache_params, cache_specific_params);
    
    cache->cache_init = Sieve_size_bucket_init;
    cache->cache_free = Sieve_size_bucket_free;
    cache->get = Sieve_size_bucket_get;
    cache->find = Sieve_size_bucket_find;
    cache->insert = Sieve_size_bucket_insert;
    cache->evict = Sieve_size_bucket_evict;
    cache->remove = Sieve_size_bucket_remove;
    cache->to_evict = Sieve_size_bucket_to_evict;

    // A flag in "ccache_params" indicates whether metadata should be tracked.
    if (ccache_params.consider_obj_metadata) { 
        cache->obj_md_size = 1;
    } else {
        cache->obj_md_size = 0;
    }

    // Initialize eviction parameters
    cache->eviction_params = malloc(sizeof(Sieve_size_bucket_params_t));
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    
    // Set default thresholds (configurable)
    params->small_threshold = 1024;        // 1KB
    params->medium_threshold = 1024*1024;      // 1MB
    
    // Initialize virtual caches
    init_virtual_cache(&params->small_cache);
    init_virtual_cache(&params->medium_cache);
    init_virtual_cache(&params->large_cache);

    return cache;
}

static void Sieve_size_bucket_free(cache_t *cache) {
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    
    virtual_cache_t *vcaches[] = {
        &params->small_cache,
        &params->medium_cache,
        &params->large_cache
    };
    
    for (int i = 0; i < 3; i++) {
        virtual_cache_obj_t *curr = vcaches[i]->head;
        while (curr != NULL) {
            virtual_cache_obj_t *next = curr->next;
            free(curr);
            curr = next;
        }
        free(vcaches[i]->obj_hash);  // Free hash table
    }
    
    free(cache->eviction_params);
    cache_struct_free(cache);
}

static bool Sieve_size_bucket_get(cache_t *cache, const request_t *req) {
    return cache_get_base(cache, req);
}

static cache_obj_t *Sieve_size_bucket_find(cache_t *cache, const request_t *req,
                              const bool update_cache) {
    cache_obj_t *obj = cache_find_base(cache, req, update_cache);
    
    if (obj != NULL && update_cache) {
        // Update frequency in virtual cache
        Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
        virtual_cache_t *vcache = get_virtual_cache(params, obj->obj_size);
        virtual_cache_obj_t *vobj = find_virtual_obj(vcache, obj->obj_id);
        if (vobj != NULL) {
            vobj->freq = 1;
        }
    }
    
    return obj;
}

static cache_obj_t *Sieve_size_bucket_insert(cache_t *cache, const request_t *req) {
    // Insert into main cache
    cache_obj_t *obj = cache_insert_base(cache, req);
    if (obj == NULL) return NULL;
    
    // Create and insert into appropriate virtual cache
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    virtual_cache_t *vcache = get_virtual_cache(params, obj->obj_size);
    virtual_cache_obj_t *vobj = create_virtual_obj(obj->obj_id, obj);
    add_to_virtual_cache(vcache, vobj);
    
    return obj;
}

static cache_obj_t *Sieve_size_bucket_to_evict(cache_t *cache, const request_t *req) {
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    
    // Get the appropriate virtual cache based on request size
    virtual_cache_t *vcache = get_virtual_cache(params, req->obj_size);
    virtual_cache_obj_t *curr = vcache->pointer == NULL ? vcache->tail : vcache->pointer;
    
    // If current cache is empty, try other caches in order
    if (curr == NULL) {
        virtual_cache_t *vcaches[] = {
            &params->large_cache,
            &params->medium_cache,
            &params->small_cache
        };
        
        for (int i = 0; i < 3; i++) {
            if (vcaches[i] == vcache) continue;
            if (vcaches[i]->tail != NULL) {
                vcache = vcaches[i];
                curr = vcaches[i]->tail;
                break;
            }
        }
    }
    
    if (curr == NULL) return NULL;
    
    // Find object with freq = 0, exactly like original Sieve
    while (curr->freq > 0) {
        curr->freq--;
        curr = curr->prev;
        if (curr == NULL) curr = vcache->tail;
    }
    
    vcache->pointer = curr->prev;
    return curr->main_obj;
}

static void Sieve_size_bucket_evict(cache_t *cache, const request_t *req) {
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    
    // Get the appropriate virtual cache based on request size
    virtual_cache_t *vcache = get_virtual_cache(params, req->obj_size);
    virtual_cache_obj_t *curr = vcache->pointer == NULL ? vcache->tail : vcache->pointer;
    
    // If current cache is empty, try other caches in order
    if (curr == NULL) {
        virtual_cache_t *vcaches[] = {
            &params->large_cache,
            &params->medium_cache,
            &params->small_cache
        };
        
        for (int i = 0; i < 3; i++) {
            if (vcaches[i] == vcache) continue;
            if (vcaches[i]->tail != NULL) {
                vcache = vcaches[i];
                curr = vcaches[i]->tail;
                break;
            }
        }
    }
    
    if (curr == NULL) {
        ERROR("Cannot find object to evict, this should not happen\n");
        return;
    }
    
    // Find object with freq = 0, exactly like original Sieve
    while (curr->freq > 0) {
        curr->freq--;
        curr = curr->prev;
        if (curr == NULL) curr = vcache->tail;
    }
    
    // Update pointer and remove object
    vcache->pointer = curr->prev;
    cache_obj_t *obj_to_evict = curr->main_obj;
    remove_from_virtual_cache(vcache, curr);
    cache_evict_base(cache, obj_to_evict, true);
}

static bool Sieve_size_bucket_remove(cache_t *cache, const obj_id_t obj_id) {
    cache_obj_t *obj = hashtable_find_obj_id(cache->hashtable, obj_id);
    if (obj == NULL) return false;
    
    // Remove from virtual cache
    Sieve_size_bucket_params_t *params = (Sieve_size_bucket_params_t *)cache->eviction_params;
    virtual_cache_t *vcache = get_virtual_cache(params, obj->obj_size);
    virtual_cache_obj_t *vobj = find_virtual_obj(vcache, obj_id);
    
    if (vobj != NULL) {
        remove_from_virtual_cache(vcache, vobj);
    }
    
    // Remove from main cache
    cache_remove_obj_base(cache, obj, true);
    return true;
}

#ifdef __cplusplus
}
#endif