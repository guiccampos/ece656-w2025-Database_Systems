

#include "../../dataStructure/hashtable/hashtable.h"
#include "../../include/libCacheSim/cache.h"

#ifdef __cplusplus
extern "C" {
#endif

//Pointers
typedef struct {
  cache_obj_t *q_head;		// Head of doubly-liked list (most recent). "q_head" is a pointer
  cache_obj_t *q_tail;		// Tail of doubly-liked list (least recent). "q_tail" is a pointer
  cache_obj_t *pointer;		// Current position of the "hand". "pointer" is a pointer
} Sieve_params_t;

// ***********************************************************************
// ****                                                               ****
// ****                   function declarations                       ****
// ****                                                               ****
// ***********************************************************************
static void Sieve_free(cache_t *cache);
static bool Sieve_get(cache_t *cache, const request_t *req);
static cache_obj_t *Sieve_find(cache_t *cache, const request_t *req,
                               const bool update_cache);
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
cache_t *Sieve_init(const common_cache_params_t ccache_params,
                    const char *cache_specific_params) {
  cache_t *cache =
      cache_struct_init("Sieve", ccache_params, cache_specific_params);
	/*
	** "Sieve_size" = Assigns a name "Sieve_size"
	** ccache_params = Initializes the common fields, like cache size, hash table and metadata
	** cache_specific_params = Is a string that can be used to pass additional configuration (eviction_window_size)
	*/


  cache->cache_init = Sieve_init;		// Initializes the cache (self-reference)
  cache->cache_free = Sieve_free;		// Calls the function "Sieve_size_free" to clean up resources 
  cache->get = Sieve_get;				// Calls the function that handle cache hits/misses
  cache->find = Sieve_find;				// Calls the function that locates objects in the cache
  cache->insert = Sieve_insert;			// Calls the function that adds the new object to the head of the cache
  cache->evict = Sieve_evict;			// Calls the function that evicts and object
  cache->remove = Sieve_remove;			// Calls the functios that removes a specific object, but it seems to be user triggered.
  cache->to_evict = Sieve_to_evict;		// Calls the function that finds the next object to evict

// A flag in "ccache_params" indicates whether metadata should be tracked.
  if (ccache_params.consider_obj_metadata) {
    cache->obj_md_size = 1;
  } else {
    cache->obj_md_size = 0;
  }

//Allocate and initialize eviction parameters
  cache->eviction_params = my_malloc(Sieve_params_t);						// Allocates memory for "Sieve_size_params_t" parameter
  memset(cache->eviction_params, 0, sizeof(Sieve_params_t));				// Initializes the memory to zero (ensures a ll fields start with default values - no bias)
  Sieve_params_t *params = (Sieve_params_t *)cache->eviction_params;		// A pointer to the allocated structure, cast to the correct type (Sieve_size_params_t *)
  params->pointer = NULL;													// Sets initial values for the pointer to be NULL
  params->q_head = NULL;													// Sets initial values for the head to be NULL
  params->q_tail = NULL;													// Sets initial values for the tail to be NULL

  return cache;																// Returns the fully initialized cache structure
}

/**
 * free resources used by this cache
 *
 * @param cache
 */
static void Sieve_free(cache_t *cache) {
  free(cache->eviction_params);												// Release memory used by the Sieve-specific eviction parameters. The "cache->eviction_params" is a pointer to a Sieve_size_params_t structure, which was allocated during cache initialization "Sieve_size_init"
  cache_struct_free(cache);													// Deallocates memory used by the generic cache structure and its components. The "cache_struct_free" is a framework function that handles the cleanup of  ccache resource, ensuring that they are properly released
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

static bool Sieve_get(cache_t *cache, const request_t *req) {				// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  bool ck_hit = cache_get_base(cache, req);									// "cache_get_base" is a helper function provided by the caching framework. it checks if the object exists in the cache by calling "cache->find", which points to the "Sieve_size_find" method
  return ck_hit;															// Returns "True" on cache hi and "False" on cache miss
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
static cache_obj_t *Sieve_find(cache_t *cache, const request_t *req,
                               const bool update_cache) {					// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size). const bool update_cache: A flag indicating whether to update the cache metadata  (such as frequency)
  cache_obj_t *cache_obj = cache_find_base(cache, req, update_cache);		// Delegates the object lookup to the framework's base function called "cache_find_base". Returns a pointer to the found object (cache_obj_t *) or NULL if the object is not found.
  if (cache_obj != NULL && update_cache) {
    cache_obj->sieve.freq = 1;												// On a hit, frequency is set to 1, but the object stays in place in the queue
  }

  return cache_obj;															// The "cache_obj_t *" returns a pointer to the found object if it exists in 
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
static cache_obj_t *Sieve_insert(cache_t *cache, const request_t *req) {	// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  Sieve_params_t *params = cache->eviction_params;							// Retrieves the Sieve-specific eviction parameters from the cache that were determined between lines "75 and 78"
  cache_obj_t *obj = cache_insert_base(cache, req);							// Delegates the insertion logic to the framework's base function called "cache_insert_base" with the updated metadata
  prepend_obj_to_head(&params->q_head, &params->q_tail, obj);				// New objects are added to the head of the queue with frequency set to 0. The "prepend_obj_to_head" seems to be a framework's base function
  obj->sieve.freq = 0;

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
  while (pointer != NULL && pointer->sieve.freq > to_evict_freq) {			// The loop will continue until an object with the "freq" parameter lower than the "to_evict_freq" or the pointer reaches the head of the queue, in which case, the value returned will be NULL. If the pointer reaches the ehad without finding an eligible object, it wraps around to the tail and continues scanning. 
    pointer = pointer->queue.prev;
  }

  /* if we have finished one around, start from the tail */
  if (pointer == NULL) {
    pointer = params->q_tail;
    while (pointer != NULL && pointer->sieve.freq > to_evict_freq) {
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
static void Sieve_evict(cache_t *cache, const request_t *req) {							// cache_t *cache: A pointer to the cache instance. const request_t *req: A pointer to the request structure, which contains details about the requested object (such as object ID, size)
  Sieve_params_t *params = cache->eviction_params;										// Retrieves the Sieve-specific eviction parameters from the cache that were determined between lines "75 and 78"

  /* if we have run one full around or first eviction */
  cache_obj_t *obj = params->pointer == NULL ? params->q_tail : params->pointer;		// Sets the starting position for the eviction scan. If the pointer is NULL (first eviction or after a full scan), it starts from the tail, otherwise it starts from the current position of the pointer

  while (obj->sieve.freq > 0) {
    obj->sieve.freq -= 1;
    obj = obj->queue.prev == NULL ? params->q_tail : obj->queue.prev;					// Ages the object by decremeting their frequency value
  }

  params->pointer = obj->queue.prev;
  remove_obj_from_list(&params->q_head, &params->q_tail, obj);
  cache_evict_base(cache, obj, true);
}

static void Sieve_remove_obj(cache_t *cache, cache_obj_t *obj_to_remove) {
  DEBUG_ASSERT(obj_to_remove != NULL);
  Sieve_params_t *params = cache->eviction_params;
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
