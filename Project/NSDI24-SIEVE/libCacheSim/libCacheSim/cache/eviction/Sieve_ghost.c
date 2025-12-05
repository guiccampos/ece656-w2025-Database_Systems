#include "../../dataStructure/hashtable/hashtable.h"
#include "../../include/libCacheSim/cache.h"
#include <stdio.h>  // For file operations

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ghost_cache {
    obj_id_t obj_id;
    struct ghost_cache *prev;
    struct ghost_cache *next;
} ghost_cache_t;

typedef struct {
    cache_obj_t *q_head;      // Head of doubly-linked list (most recent)
    cache_obj_t *q_tail;      // Tail of doubly-linked list (least recent)
    cache_obj_t *pointer;     // Current position of the "hand"
    ghost_cache_t *ghost_head; // Head of ghost list (most recent)
    ghost_cache_t *ghost_tail; // Tail of ghost list (least recent)
    FILE *eviction_log;       // File pointer for logging evictions
    FILE *cache_hit_count_log; // File pointer for logging cache hit counts

    int ghost_size;           // Current size of Ghost Cache
    int max_ghost_size;       // Maximum size of Ghost Cache 
    int ghost_hit_count;      // Number of ghost cache hits
    int ghost_miss_count;     // Number of ghost cache misses
    FILE *ghost_hit_log;      // File pointer for logging ghost cache hits
    FILE *ghost_ratio_log;    // Log file for ghost cache hit/miss ratios

} Sieve_params_t;


// ***********************************************************************
// ****                                                               ****
// ****                   function declarations                       ****
// ****                                                               ****
// ***********************************************************************
static void Sieve_free(cache_t *cache);
static bool Sieve_get(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_find(cache_t *cache, const request_t *req, const bool update_cache);
static cache_obj_t *Sieve_insert(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_to_evict(cache_t *cache, const request_t *req);
static void Sieve_evict(cache_t *cache, const request_t *req);
static bool Sieve_remove(cache_t *cache, const obj_id_t obj_id);

// ***********************************************************************
// ****                                                               ****
// ****                   end user facing functions                   ****
// ****                                                               ****
// ****                       init, free, get                         ****
// ***********************************************************************

/**
 * @brief initialize cache
 *
 * @param ccache_params some common cache parameters
 * @param cache_specific_params cache specific parameters, see parse_params
 * function or use -e "print" with the cachesim binary
 */
 
// Initializes the generic cache structure.
cache_t *Sieve_ghost_init(const common_cache_params_t ccache_params,
                    const char *cache_specific_params) {
    cache_t *cache = cache_struct_init("Sieve_ghost", ccache_params, cache_specific_params);

    cache->cache_init = Sieve_ghost_init;
    cache->cache_free = Sieve_free;
    cache->get = Sieve_get;
    cache->find = Sieve_find;
    cache->insert = Sieve_insert;
    cache->evict = Sieve_evict;
    cache->remove = Sieve_remove;
    cache->to_evict = Sieve_to_evict;

    if (ccache_params.consider_obj_metadata) {
        cache->obj_md_size = 1;
    } else {
        cache->obj_md_size = 0;
    }

    cache->eviction_params = my_malloc(Sieve_params_t);
    memset(cache->eviction_params, 0, sizeof(Sieve_params_t));
    Sieve_params_t *params = (Sieve_params_t *)cache->eviction_params;
    params->pointer = NULL;
    params->q_head = NULL;
    params->q_tail = NULL;
    params->ghost_head = NULL;
    params->ghost_tail = NULL;
    params->ghost_size = 0;
    params->max_ghost_size = 2500;  // Hardcoded to 100
    
    /*
    // Open log file for writing eviction information
    params->eviction_log = fopen("sieve_cache_eviction_log.txt", "w");
    if (params->eviction_log == NULL) {
        perror("Failed to open eviction log file");
        // Continue without logging if file can't be opened
    } else {
        fprintf(params->eviction_log, "# Sieve Cache Eviction Log\n");
        fprintf(params->eviction_log, "# Object ID\n");
        fflush(params->eviction_log);
    }
    */
    
    /*
    params->cache_hit_count_log = fopen("Sieve_cache_hit_count.txt", "w");
    if (params->cache_hit_count_log == NULL) {
        perror("Failed to open cache hit count log file");
        // Continue without logging if file can't be opened
    } else {
        fprintf(params->cache_hit_count_log, "# Sieve Cache Hit Count Log\n");
        fprintf(params->cache_hit_count_log, "# Object ID, Hit Count\n");
        fflush(params->cache_hit_count_log);
    }    
    */

    
    // Open log file for writing ghost cache hit information
    params->ghost_hit_log = fopen("sieve_ghost_hit_log.txt", "w");
    if (params->ghost_hit_log == NULL) {
        perror("Failed to open ghost hit log file");
        // Continue without logging if file can't be opened
    } else {
        fprintf(params->ghost_hit_log, "# Sieve Ghost Cache Hit Log\n");
        fprintf(params->ghost_hit_log, "# Object ID\n");
        fflush(params->ghost_hit_log);
    }    
    
    params->ghost_hit_count = 0;
    params->ghost_miss_count = 0;
    
    // Open log file for ghost cache ratios
    params->ghost_ratio_log = fopen("sieve_ghost_cache_ratio.txt", "w");
    if (params->ghost_ratio_log == NULL) {
        perror("Failed to open ghost cache ratio log file");
    } else {
        fprintf(params->ghost_ratio_log, "# test\n");
        fflush(params->ghost_ratio_log);
    }    

    return cache;
}

/**
 * free resources used by this cache
 *
 * @param cache
 */
// Update the free function
static void Sieve_free(cache_t *cache) {
    Sieve_params_t *params = (Sieve_params_t *)cache->eviction_params;
    

    // Close ghost hit log file if it's open
    if (params->ghost_hit_log != NULL) {
        fclose(params->ghost_hit_log);
        params->ghost_hit_log = NULL;
    }

    /*
    // Close cache hit count log file if it's open
    if (params->cache_hit_count_log != NULL) {
        fclose(params->cache_hit_count_log);
        params->cache_hit_count_log = NULL;
    }
    */

    /*
    // Close eviction log file if it's open
    if (params->eviction_log != NULL) {
        fclose(params->eviction_log);
        params->eviction_log = NULL;
    }
    */

    // Calculate and log ghost cache hit/miss ratios
    if (params->ghost_ratio_log != NULL) {
        int total_ghost_accesses = params->ghost_hit_count + params->ghost_miss_count;
        double ghost_hit_ratio = total_ghost_accesses > 0 
            ? (double)params->ghost_hit_count / total_ghost_accesses 
            : 0.0;
        double ghost_miss_ratio = total_ghost_accesses > 0 
            ? (double)params->ghost_miss_count / total_ghost_accesses 
            : 0.0;

        fprintf(params->ghost_ratio_log, "Ghost Cache Statistics:\n");
        fprintf(params->ghost_ratio_log, "Total Ghost Accesses: %d\n", total_ghost_accesses);
        fprintf(params->ghost_ratio_log, "Ghost Hit Count: %d\n", params->ghost_hit_count);
        fprintf(params->ghost_ratio_log, "Ghost Miss Count: %d\n", params->ghost_miss_count);
        fprintf(params->ghost_ratio_log, "Ghost Hit Ratio: %.4f (%.2f%%)\n", 
                ghost_hit_ratio, ghost_hit_ratio * 100);
        fprintf(params->ghost_ratio_log, "Ghost Miss Ratio: %.4f (%.2f%%)\n", 
                ghost_miss_ratio, ghost_miss_ratio * 100);
        
        fclose(params->ghost_ratio_log);
        params->ghost_ratio_log = NULL;
    }

    // Free ghost list
    ghost_cache_t *current = params->ghost_head;
    while (current != NULL) {
        ghost_cache_t *next = current->next;
        free(current);
        current = next;
    }
    
    free(cache->eviction_params);
    cache_struct_free(cache);
}

static void add_to_ghost_cache(Sieve_params_t *params, obj_id_t obj_id) {
    // Create new ghost_cache_t structure
    ghost_cache_t *new_entry = malloc(sizeof(ghost_cache_t));
    new_entry->obj_id = obj_id;
    new_entry->next = NULL;
    new_entry->prev = NULL;

    // If ghost list is empty
    if (params->ghost_head == NULL) {
        params->ghost_head = new_entry;
        params->ghost_tail = new_entry;
        params->ghost_size = 1;
        return;
    }

    // Add to front of list (most recent)
    new_entry->next = params->ghost_head;
    params->ghost_head->prev = new_entry;
    params->ghost_head = new_entry;

    // If we've exceeded max size, remove oldest entry
    if (params->ghost_size >= params->max_ghost_size) {
        ghost_cache_t *oldest = params->ghost_tail;
        params->ghost_tail = oldest->prev;
        params->ghost_tail->next = NULL;
        free(oldest);
    } else {
        params->ghost_size++;
    }
}

// Helper function to check if an object exists in Ghost Cache
static bool is_in_ghost_cache(Sieve_params_t *params, obj_id_t obj_id) {
    ghost_cache_t *current = params->ghost_head;
    
    while (current != NULL) {
        if (current->obj_id == obj_id) {
            // Log ghost cache hit
            if (params->ghost_hit_log != NULL) {
                fprintf(params->ghost_hit_log, "%ld\n", (long)obj_id);
                fflush(params->ghost_hit_log);  // Ensure data is written immediately
            }          
            
            // Increment ghost hit count
            params->ghost_hit_count++;            
            
            // Remove the found entry from the ghost cache
            if (current->prev != NULL) {
                current->prev->next = current->next;
            } else {
                // If this is the head
                params->ghost_head = current->next;
            }
            
            if (current->next != NULL) {
                current->next->prev = current->prev;
            } else {
                // If this is the tail
                params->ghost_tail = current->prev;
            }
            
            // Update ghost cache size
            params->ghost_size--;
            
            // Calculate and log hit/miss ratio in real-time
            int total_ghost_accesses = params->ghost_hit_count + params->ghost_miss_count;
            if (total_ghost_accesses > 0 && params->ghost_ratio_log != NULL) {
                double ghost_hit_ratio = (double)params->ghost_hit_count / total_ghost_accesses;
                double ghost_miss_ratio = (double)params->ghost_miss_count / total_ghost_accesses;
                
                // Overwrite the file each time to keep the most recent statistics
                rewind(params->ghost_ratio_log);
                fprintf(params->ghost_ratio_log, "Ghost Cache Real-time Statistics:\n");
                fprintf(params->ghost_ratio_log, "Total Ghost Accesses: %d\n", total_ghost_accesses);
                fprintf(params->ghost_ratio_log, "Ghost Hit Count: %d\n", params->ghost_hit_count);
                fprintf(params->ghost_ratio_log, "Ghost Miss Count: %d\n", params->ghost_miss_count);
                fprintf(params->ghost_ratio_log, "Ghost Hit Ratio: %.4f (%.2f%%)\n", 
                        ghost_hit_ratio, ghost_hit_ratio * 100);
                fprintf(params->ghost_ratio_log, "Ghost Miss Ratio: %.4f (%.2f%%)\n", 
                        ghost_miss_ratio, ghost_miss_ratio * 100);
                
                fflush(params->ghost_ratio_log);
            }
            
            // Free the removed entry
            free(current);
            return true;
        }
        current = current->next;
    }

    // If not found, increment ghost miss count
    params->ghost_miss_count++;
    
    // Calculate and log hit/miss ratio in real-time for miss case
    int total_ghost_accesses = params->ghost_hit_count + params->ghost_miss_count;
    if (total_ghost_accesses > 0 && params->ghost_ratio_log != NULL) {
        double ghost_hit_ratio = (double)params->ghost_hit_count / total_ghost_accesses;
        double ghost_miss_ratio = (double)params->ghost_miss_count / total_ghost_accesses;
        
        // Overwrite the file each time to keep the most recent statistics
        rewind(params->ghost_ratio_log);
        fprintf(params->ghost_ratio_log, "Ghost Cache Real-time Statistics:\n");
        fprintf(params->ghost_ratio_log, "Total Ghost Accesses: %d\n", total_ghost_accesses);
        fprintf(params->ghost_ratio_log, "Ghost Hit Count: %d\n", params->ghost_hit_count);
        fprintf(params->ghost_ratio_log, "Ghost Miss Count: %d\n", params->ghost_miss_count);
        fprintf(params->ghost_ratio_log, "Ghost Hit Ratio: %.4f (%.2f%%)\n", 
                ghost_hit_ratio, ghost_hit_ratio * 100);
        fprintf(params->ghost_ratio_log, "Ghost Miss Ratio: %.4f (%.2f%%)\n", 
                ghost_miss_ratio, ghost_miss_ratio * 100);
        
        fflush(params->ghost_ratio_log);
    }
    
    return false;
}

static bool Sieve_get(cache_t *cache, const request_t *req) {				// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  bool ck_hit = cache_get_base(cache, req);									// "cache_get_base" is a helper function provided by the caching framework. it checks if the object exists in the cache by calling "cache->find", which points to the "Sieve_size_find" method
  return ck_hit;															// Returns "True" on cache hi and "False" on cache miss
}

// ***********************************************************************
// ****                                                               ****
// ****       developer facing APIs (used by cache developer)         ****
// ****                                                               ****
// ***********************************************************************

static cache_obj_t *Sieve_find(cache_t *cache, const request_t *req,
                               const bool update_cache) {
  cache_obj_t *cache_obj = cache_find_base(cache, req, update_cache);
  if (cache_obj != NULL && update_cache) {
    cache_obj->sieve_ghost.freq = 1;
    // Increment hit counter when object is found in cache
    cache_obj->sieve_ghost.cache_hit_count++;
  }

  return cache_obj;
}

// Update the insert function
static cache_obj_t *Sieve_insert(cache_t *cache, const request_t *req) {
    Sieve_params_t *params = cache->eviction_params;
    
    cache_obj_t *obj = cache_insert_base(cache, req);
    
    // Initialize frequency and hit counter to 0 by default
    obj->sieve_ghost.freq = 0;
    obj->sieve_ghost.cache_hit_count = 0;
    
    // Check if object exists in ghost cache
    bool ghost_hit = is_in_ghost_cache(params, req->obj_id);
    
    if (ghost_hit) {
        // Ghost cache hit - mark with freq = 1
        obj->sieve_ghost.freq = 1;
        
        // Insert after the hand pointer (i.e., between hand and head)
        if (params->pointer != NULL) {
            // Insert between pointer and the element before it (toward the head)
            cache_obj_t *insert_after = params->pointer;
            
            // Connect the new object with its neighbors
            obj->queue.next = insert_after->queue.next;
            obj->queue.prev = insert_after;
            
            // Update the neighbors to point to the new object
            if (insert_after->queue.next != NULL) {
                insert_after->queue.next->queue.prev = obj;
            } else {
                // If inserting after the last element, update q_tail
                params->q_tail = obj;
            }
            insert_after->queue.next = obj;
        } else {
            // If pointer is NULL, prepend to head as before
            prepend_obj_to_head(&params->q_head, &params->q_tail, obj);
        }
    } else {
        // Normal insert at the head
        prepend_obj_to_head(&params->q_head, &params->q_tail, obj);
    }
    
    return obj;
}


/**
 * @brief find the object to be evicted
 * this function does not actually evict the object or update metadata
 * not all eviction algorithms support this function
 * because the eviction logic cannot be decoupled from finding eviction
 * candidate, so use assert(false) if you cannot support this function
 *
 * @param cache the cache
 * @return the object to be evicted
 */
static cache_obj_t *Sieve_to_evict_with_freq(cache_t *cache,
                                             const request_t *req,
                                             int to_evict_freq) {			// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size) and the frequency threshold
  Sieve_params_t *params = cache->eviction_params;							// Retrieves the Sieve-specific eviction parameters from the cache that were determined between lines "75 and 78"
  cache_obj_t *pointer = params->pointer;

  /* if we have run one full around or first eviction */
  if (pointer == NULL) pointer = params->q_tail;							// Ensures the pointer starts at the tail of the queue if it is NULL. Or, if the pointer has wrapped around, it starts scanning from the tail

  /* find the first untouched */
  while (pointer != NULL && pointer->sieve_ghost.freq > to_evict_freq) {			// The loop will continue until an object with the "freq" parameter lower than the "to_evict_freq" or the pointer reaches the head of the queue, in which case, the value returned will be NULL. If the pointer reaches the ehad without finding an eligible object, it wraps around to the tail and continues scanning. 
    pointer = pointer->queue.prev;
  }

  /* if we have finished one around, start from the tail */
  if (pointer == NULL) {
    pointer = params->q_tail;
    while (pointer != NULL && pointer->sieve_ghost.freq > to_evict_freq) {
      pointer = pointer->queue.prev;
    }
  }

  if (pointer == NULL) return NULL;											// Returns the found object

  return pointer;
}

static cache_obj_t *Sieve_to_evict(cache_t *cache, const request_t *req) {	// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  // because we do not change the frequency of the object,
  // if all objects have frequency 1, we may return NULL
  int to_evict_freq = 0;													// Sets initial frequency value for eviction

  cache_obj_t *obj_to_evict =
      Sieve_to_evict_with_freq(cache, req, to_evict_freq);					// Calls the "Sieve_size_to_evict_with_freq" method to find an object with the frequency lower or equal to the assigned value on "to_evict_freq"

  while (obj_to_evict == NULL) {											
    to_evict_freq += 1;														// If no object is found with "freq <= to_evict_freq", the function increments the "to_evict_freq" variable value and retries.

    obj_to_evict = Sieve_to_evict_with_freq(cache, req, to_evict_freq);		// Calls the "Sieve_size_to_evict_with_freq" method to find an object with the frequency lower or equal to the assigned value on "to_evict_freq"
  }

  return obj_to_evict;														// Returns the selected eviction candidate back the to the caller
}

/**
 * @brief evict an object from the cache
 * it needs to call cache_evict_base before returning
 * which updates some metadata such as n_obj, occupied size, and hash table
 *
 * @param cache
 * @param req not used
 * @param evicted_obj if not NULL, return the evicted object to caller
 */
// Update the evict function
static void Sieve_evict(cache_t *cache, const request_t *req) {
    Sieve_params_t *params = cache->eviction_params;

    cache_obj_t *obj = params->pointer == NULL ? params->q_tail : params->pointer;

    while (obj->sieve_ghost.freq > 0) {
        obj->sieve_ghost.freq -= 1;
        obj = obj->queue.prev == NULL ? params->q_tail : obj->queue.prev;
    }

    params->pointer = obj->queue.prev;
    remove_obj_from_list(&params->q_head, &params->q_tail, obj);
    
     /*
    // Log the evicted object ID to file
    if (params->eviction_log != NULL) {
        fprintf(params->eviction_log, "%ld\n", (long)obj->obj_id);
        fflush(params->eviction_log);  // Ensure data is written immediately
    }
     */

    /*
    // Log the object ID and hit count to file
    if (params->cache_hit_count_log != NULL) {
        fprintf(params->cache_hit_count_log, "%ld, %d\n", 
                (long)obj->obj_id, obj->sieve_ghost.cache_hit_count);
        fflush(params->cache_hit_count_log);  // Ensure data is written immediately
    }    
    */
    
    // Add object ID to ghost cache before evicting
    add_to_ghost_cache(params, obj->obj_id);
    
    // Reset hit counter when evicting (unnecessary but good practice)
    obj->sieve_ghost.cache_hit_count = 0;
    
    cache_evict_base(cache, obj, true);
}


static void Sieve_remove_obj(cache_t *cache, cache_obj_t *obj_to_remove) {
  DEBUG_ASSERT(obj_to_remove != NULL);
  Sieve_params_t *params = cache->eviction_params;
  
   /*
  // Log the removed object ID to file (also considered as eviction)
  if (params->eviction_log != NULL) {
      fprintf(params->eviction_log, "%ld\n", (long)obj_to_remove->obj_id);
      fflush(params->eviction_log);
  }
   */

  /*
  // Log the removed object ID and hit count to file
  if (params->cache_hit_count_log != NULL) {
      fprintf(params->cache_hit_count_log, "%ld, %d\n", 
              (long)obj_to_remove->obj_id, obj_to_remove->sieve_ghost.cache_hit_count);
      fflush(params->cache_hit_count_log);
  }
  */

  if (obj_to_remove == params->pointer) {
    params->pointer = obj_to_remove->queue.prev;
  }
  remove_obj_from_list(&params->q_head, &params->q_tail, obj_to_remove);
  
  // Reset hit counter when removing
  obj_to_remove->sieve_ghost.cache_hit_count = 0;
  
  cache_remove_obj_base(cache, obj_to_remove, true);
}

/**
 * @brief remove an object from the cache
 * this is different from cache_evict because it is used to for user trigger
 * remove, and eviction is used by the cache to make space for new objects
 *
 * it needs to call cache_remove_obj_base before returning
 * which updates some metadata such as n_obj, occupied size, and hash table
 *
 * @param cache
 * @param obj_id
 * @return true if the object is removed, false if the object is not in the
 * cache
 */
static bool Sieve_remove(cache_t *cache, const obj_id_t obj_id) {
  cache_obj_t *obj = hashtable_find_obj_id(cache->hashtable, obj_id);
  if (obj == NULL) {
    return false;
  }

  Sieve_remove_obj(cache, obj);

  return true;
}

static void Sieve_verify(cache_t *cache) {
  Sieve_params_t *params = cache->eviction_params;
  int64_t n_obj = 0, n_byte = 0;
  cache_obj_t *obj = params->q_head;

  while (obj != NULL) {
    assert(hashtable_find_obj_id(cache->hashtable, obj->obj_id) != NULL);
    n_obj++;
    n_byte += obj->obj_size;
    obj = obj->queue.next;
  }

  assert(n_obj == cache->get_n_obj(cache));
  assert(n_byte == cache->get_occupied_byte(cache));
}

#ifdef __cplusplus
}
#endif