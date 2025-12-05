#include "../../dataStructure/hashtable/hashtable.h"
#include "../../include/libCacheSim/cache.h"
#include "../../include/libCacheSim/prefetchAlgo.h"

#ifdef __cplusplus
extern "C" {
#endif

//Pointers
typedef struct {
  cache_obj_t *q_head;      // Head of doubly-liked list (most recent). "q_head" is a pointer
  cache_obj_t *q_tail;      // Tail of doubly-liked list (least recent). "q_tail" is a pointer
  cache_obj_t *pointer;     // Current position of the "hand". "pointer" is a pointer
  
  int eviction_window_size; // # of objects to inspect per eviction. A.K.A. how far are we looking ahead
} Sieve_size_params_t;

// ***********************************************************************
// ****                                                               ****
// ****                   function declarations                       ****
// ****                                                               ****
// ***********************************************************************
static void Sieve_size_free(cache_t *cache);
static bool Sieve_size_get(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_size_find(cache_t *cache, const request_t *req, const bool update_cache);
static cache_obj_t *Sieve_size_insert(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_size_to_evict(cache_t *cache, const request_t *req);
static void Sieve_size_evict(cache_t *cache, const request_t *req);
static bool Sieve_size_remove(cache_t *cache, const obj_id_t obj_id);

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
cache_t *Sieve_size_init(const common_cache_params_t ccache_params, const char *cache_specific_params) { 
  cache_t *cache = cache_struct_init("Sieve_size", ccache_params, cache_specific_params); 
	/*
	** "Sieve_size" = Assigns a name "Sieve_size"
	** ccache_params = Initializes the common fields, like cache size, hash table and metadata
	** cache_specific_params = Is a string that can be used to pass additional configuration (eviction_window_size)
	*/

  cache->cache_init = Sieve_size_init; 		// Initializes the cache (self-reference)
  cache->cache_free = Sieve_size_free; 		// Calls the function "Sieve_size_free" to clean up resources 
  cache->get = Sieve_size_get; 				// Calls the function that handle cache hits/misses
  cache->find = Sieve_size_find; 			// Calls the function that locates objects in the cache
  cache->insert = Sieve_size_insert; 		// Calls the function that adds the new object to the head of the cache
  cache->evict = Sieve_size_evict;			// Calls the function that evicts and object
  cache->remove = Sieve_size_remove;		// Calls the functios that removes a specific object, but it seems to be user triggered.
  cache->to_evict = Sieve_size_to_evict;	// Calls the function that finds the next object to evict

// A flag in "ccache_params" indicates whether metadata should be tracked.
  if (ccache_params.consider_obj_metadata) { 
    cache->obj_md_size = 1; 
  } else {
    cache->obj_md_size = 0;
  }

//Allocate and initialize eviction parameters
  cache->eviction_params = my_malloc(Sieve_size_params_t);							// Allocates memory for "Sieve_size_params_t" parameter
  memset(cache->eviction_params, 0, sizeof(Sieve_size_params_t));				// Initializes the memory to zero (ensures a ll fields start with default values - no bias)
  Sieve_size_params_t *params = (Sieve_size_params_t *)cache->eviction_params;		// A pointer to the allocated structure, cast to the correct type (Sieve_size_params_t *)
  params->pointer = NULL;															// Sets initial values for the pointer to be NULL
  params->q_head  = NULL;															// Sets initial values for the head to be NULL
  params->q_tail  = NULL;															// Sets initial values for the tail to be NULL
  params->eviction_window_size = 1000; 								// The number of objects in the look-ahead feature
  return cache;																		    // Returns the fully initialized cache structure
}


// ***********************************************************************
// ****                                                               ****
// ****                   function structures                         ****
// ****                                                               ****
// ***********************************************************************
/**
 * free resources used by this cache
 *
 * @param cache
 */
static void Sieve_size_free(cache_t *cache) {
  free(cache->eviction_params); 													// Release memory used by the Sieve-specific eviction parameters. The "cache->eviction_params" is a pointer to a Sieve_size_params_t structure, which was allocated during cache initialization "Sieve_size_init"
  cache_struct_free(cache); 														// Deallocates memory used by the generic cache structure and its components. The "cache_struct_free" is a framework function that handles the cleanup of  ccache resource, ensuring that they are properly released
}

/**
 * @brief this function is the user facing API
 * it performs the following logic
 *
 * ```
 * if obj in cache:
 *    update_metadata
 *    return true
 * else:
 *    if cache does not have enough space:
 *        evict until it has space to insert
 *    insert the object
 *    return false
 * ```
 *
 * @param cache
 * @param req
 * @return true if cache hit, false if cache miss
 */
static bool Sieve_size_get(cache_t *cache, const request_t *req) {
  
  cache->n_req += 1;

  VERBOSE("******* %s req %ld, obj %ld, obj_size %ld, cache size %ld/%ld\n",
          cache->cache_name, cache->n_req, req->obj_id, req->obj_size,
          cache->get_occupied_byte(cache), cache->cache_size);

  cache_obj_t *obj = cache->find(cache, req, true);
  bool ck_hit = (obj != NULL);

  if (ck_hit) {
    VVERBOSE("req %ld, obj %ld --- cache hit\n", cache->n_req, req->obj_id);
  } else if (!cache->can_insert(cache, req)) {
    VVERBOSE("req %ld, obj %ld --- cache miss cannot insert\n", cache->n_req,
             req->obj_id);
  } else {
    while (cache->get_occupied_byte(cache) + req->obj_size +
               cache->obj_md_size >
           cache->cache_size) {
      cache->evict(cache, req);
    }
    cache->insert(cache, req);
  }

  if (cache->prefetcher && cache->prefetcher->prefetch) {
    cache->prefetcher->prefetch(cache, req);
  }

  return ck_hit; 																	// Returns "True" on cache hi and "False" on cache miss
}



// ***********************************************************************
// ****                                                               ****
// ****       developer facing APIs (used by cache developer)         ****
// ****                                                               ****
// ***********************************************************************

/**
 * @brief find an object in the cache
 *
 * @param cache
 * @param req
 * @param update_cache whether to update the cache,
 *  if true, the object is promoted
 *  and if the object is expired, it is removed from the cache
 * @return the object or NULL if not found
 */
 
// Cache Hit Handling Function
static cache_obj_t *Sieve_size_find(cache_t *cache, const request_t *req, const bool update_cache) {		// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size). const bool update_cache: A flag indicating whether to update the cache metadata  (such as frequency)
  cache_obj_t *cache_obj = cache_find_base(cache, req, update_cache); 										// Delegates the object lookup to the framework's base function called "cache_find_base". Returns a pointer to the found object (cache_obj_t *) or NULL if the object is not found.
  if (cache_obj != NULL && update_cache) { 																	
    cache_obj->sieve_size.freq = 1; 																		// On a hit, frequency is set to 1, but the object stays in place in the queue
  }
  return cache_obj; 																						// The "cache_obj_t *" returns a pointer to the found object if it exists in the cache, otherwise it returns "NULL"
}

/**
 * @brief insert an object into the cache,
 * update the hash table and cache metadata
 * this function assumes the cache has enough space
 * eviction should be
 * performed before calling this function
 *
 * @param cache
 * @param req
 * @return the inserted object
 */
 
// Insertion Function
static cache_obj_t *Sieve_size_insert(cache_t *cache, const request_t *req) {								// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  Sieve_size_params_t *params = cache->eviction_params;														// Retrieves the Sieve-specific eviction parameters from the cache that were determined between lines "75 and 78"
  cache_obj_t *obj = cache_insert_base(cache, req);															// Delegates the insertion logic to the framework's base function called "cache_insert_base" with the updated metadata
  prepend_obj_to_head(&params->q_head, &params->q_tail, obj); 												// New objects are added to the head of the queue with frequency set to 0. The "prepend_obj_to_head" seems to be a framework's base function
  obj->sieve_size.freq = 0; 
  return obj;
}

static cache_obj_t *Sieve_size_evict_largest_from_window(cache_t *cache, cache_obj_t *first_obj_in_window) {
  Sieve_size_params_t *params     = cache->eviction_params;
  cache_obj_t *pointer            = first_obj_in_window;
  cache_obj_t *eviction_candidate = first_obj_in_window;
  int         window_remainder    = params->eviction_window_size;
  

  while (window_remainder-- > 0) {

    /* if we have run one full around or first eviction */
    if (pointer == NULL) pointer = params->q_tail;
    
    // Only consider objects whose frequency is <= the threshold.
    if (pointer->sieve_size.freq == 0) {
      // Choose the object with the largest size.
      if (eviction_candidate == NULL || pointer->obj_size > eviction_candidate->obj_size) {
        eviction_candidate = pointer;
      }
    }
    // Move to the next object in the list.
    pointer = pointer->queue.prev;
  }

  return eviction_candidate;
}

static cache_obj_t *Sieve_size_to_evict(cache_t *cache, const request_t *req) {

  Sieve_size_params_t *params = cache->eviction_params;

  /* if we have run one full around or first eviction */
  cache_obj_t *obj = params->pointer == NULL ? params->q_tail : params->pointer; // Sets the starting position for the eviction scan. If the pointer is NULL (first eviction or after a full scan), it starts from the tail, otherwise it starts from the current position of the pointer

  cache_obj_t *start_obj = obj; // Remember where we started
  bool full_circle = false;

  while (obj->sieve_size.freq > 0) {
    // In Sieve_size_to_evict, we do not age the object
    obj = obj->queue.prev == NULL ? params->q_tail : obj->queue.prev;
    
    // If we've gone full circle and still haven't found an object with freq=0
    if (obj == start_obj) {
      full_circle = true;
      break;
    }
  }

  // If we did a full circle and found no object with freq=0, choose the starting object
  if (full_circle) {
    return params->pointer == NULL ? params->q_tail : params->pointer;
  }

  cache_obj_t *obj_to_evict = Sieve_size_evict_largest_from_window(cache, obj);

  return obj_to_evict;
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
static void Sieve_size_evict(cache_t *cache, const request_t *req) {
  Sieve_size_params_t *params = cache->eviction_params;

  /* if we have run one full around or first eviction */
  cache_obj_t *obj = params->pointer == NULL ? params->q_tail : params->pointer; // Sets the starting position for the eviction scan. If the pointer is NULL (first eviction or after a full scan), it starts from the tail, otherwise it starts from the current position of the pointer

  while (obj->sieve_size.freq > 0) {
    obj->sieve_size.freq -= 1; // Ages the object by decremeting their frequency value
    obj = obj->queue.prev == NULL ? params->q_tail : obj->queue.prev;
  }

  cache_obj_t *obj_to_evict = Sieve_size_evict_largest_from_window(cache, obj);

  // Update the pointer to the next object to evict.
  if (obj_to_evict == obj) {
    params->pointer = obj->queue.prev;
  } else {
    params->pointer = obj;
  }
  
  remove_obj_from_list(&params->q_head, &params->q_tail, obj_to_evict);
  cache_evict_base(cache, obj_to_evict, true);
}

static void Sieve_size_remove_obj(cache_t *cache, cache_obj_t *obj_to_remove) {
  DEBUG_ASSERT(obj_to_remove != NULL);
  Sieve_size_params_t *params = cache->eviction_params;
  if (obj_to_remove == params->pointer) {
    params->pointer = obj_to_remove->queue.prev;
  }
  remove_obj_from_list(&params->q_head, &params->q_tail, obj_to_remove);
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
static bool Sieve_size_remove(cache_t *cache, const obj_id_t obj_id) {
  cache_obj_t *obj = hashtable_find_obj_id(cache->hashtable, obj_id);
  if (obj == NULL) {
    return false;
  }

  Sieve_size_remove_obj(cache, obj);

  return true;
}

static void Sieve_size_verify(cache_t *cache) {
  Sieve_size_params_t *params = cache->eviction_params;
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
