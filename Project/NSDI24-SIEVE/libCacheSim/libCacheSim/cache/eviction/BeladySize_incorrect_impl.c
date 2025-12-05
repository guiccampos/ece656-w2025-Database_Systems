//
//  the BeladySize eviction algorithm (MIN)
//
//
//  BeladySize.c
//  libCacheSim
//
//
// Created by Juncheng Yang on 3/30/21.
//

#include "../../dataStructure/hashtable/hashtable.h"
#include "../../dataStructure/pqueue.h"
#include "../../include/libCacheSim/evictionAlgo.h"
#include "../../include/libCacheSim/prefetchAlgo.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BeladySize_params {
  /* a priority queue recording the next access time * object size */
  pqueue_t *pq;
} BeladySize_params_t;

// #define EVICT_IMMEDIATELY_IF_NO_FUTURE_ACCESS 1

// ***********************************************************************
// ****                                                               ****
// ****                   function declarations                       ****
// ****                                                               ****
// ***********************************************************************

static void BeladySize_free(cache_t *cache);
static bool BeladySize_get(cache_t *cache, const request_t *req);
static cache_obj_t *BeladySize_find(cache_t *cache, const request_t *req,
                                const bool update_cache);
static cache_obj_t *BeladySize_insert(cache_t *cache, const request_t *req);
static cache_obj_t *BeladySize_to_evict(cache_t *cache, const request_t *req);
static void BeladySize_evict(cache_t *cache, const request_t *req);
static bool BeladySize_remove(cache_t *cache, const obj_id_t obj_id);
static void BeladySize_remove_obj(cache_t *cache, cache_obj_t *obj);

// ***********************************************************************
// ****                                                               ****
// ****                   end user facing functions                   ****
// ****                                                               ****
// ****                       init, free, get                         ****
// ***********************************************************************

/**
 * @brief initialize a BeladySize cache
 *
 * @param ccache_params some common cache parameters
 * @param cache_specific_params BeladySize specific parameters, should be NULL
 */
cache_t *BeladySize_init(const common_cache_params_t ccache_params,
                     __attribute__((unused))
                     const char *cache_specific_params) {
  cache_t *cache = cache_struct_init("BeladySize", ccache_params, cache_specific_params);
  cache->cache_init = BeladySize_init;
  cache->cache_free = BeladySize_free;
  cache->get = BeladySize_get;
  cache->find = BeladySize_find;
  cache->insert = BeladySize_insert;
  cache->evict = BeladySize_evict;
  cache->to_evict = BeladySize_to_evict;
  cache->remove = BeladySize_remove;

  BeladySize_params_t *params = my_malloc(BeladySize_params_t);
  cache->eviction_params = params;

  params->pq = pqueue_init((unsigned long)8e6);
  return cache;
}

/**
 * free resources used by this cache
 *
 * @param cache
 */
static void BeladySize_free(cache_t *cache) {
  BeladySize_params_t *params = cache->eviction_params;
  pq_node_t *node = pqueue_pop(params->pq);
  while (node) {
    my_free(sizeof(pq_node_t), node);
    node = pqueue_pop(params->pq);
  }
  pqueue_free(params->pq);

  cache_struct_free(cache);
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
static bool BeladySize_get(cache_t *cache, const request_t *req) {
  /* -2 means the trace does not have next_access ts information */
  DEBUG_ASSERT(req->next_access_vtime != -2);
  BeladySize_params_t *params = cache->eviction_params;

  DEBUG_ASSERT(cache->n_obj == params->pq->size - 1);
  
  cache->n_req += 1;

  // Toggle for detailed INFO logging
  #define ENABLE_DETAILED_LOGGING 0

  cache_obj_t *obj = cache->find(cache, req, true);
  bool hit = (obj != NULL);

  #if ENABLE_DETAILED_LOGGING
  if (hit) {
    INFO("CACHE HIT: obj %lu\n", req->obj_id);
  } else if (!cache->can_insert(cache, req)) {
    INFO("CANNOT INSERT: obj %lu (too large or admission denied)\n", req->obj_id);
  }
  #endif
  
  bool should_insert = true;

  if (!hit && cache->can_insert(cache, req)) {
    // Special BeladySize logic: Check if the new object would be immediately evicted
    int64_t new_obj_priority = req->next_access_vtime * req->obj_size;
    int64_t next_to_evict_pri = 0;
    
    if (req->next_access_vtime == INT64_MAX) {
      should_insert = false;
    }

    pq_node_t *next_to_evict = (pq_node_t *)pqueue_peek(params->pq);
    if (next_to_evict) {
      // pqueue_pri_t next_to_evict_pri = params->pq->getpri(next_to_evict);
      int64_t next_to_evict_pri = next_to_evict->pri.pri;
    }

    // IF we need to evict in order to have enough space, check if the new object has lower priority than the object that would be evicted
    if ((cache->get_occupied_byte(cache) + req->obj_size + cache->obj_md_size) > cache->cache_size) {
      #if ENABLE_DETAILED_LOGGING
      INFO("NEED EVICTION: current size %ld, new obj size %ld, cache size %ld\n", 
           cache->get_occupied_byte(cache), req->obj_size, cache->cache_size);
      #endif
      
      if (next_to_evict) {
        #if ENABLE_DETAILED_LOGGING
        INFO("COMPARE: new obj priority %ld vs eviction candidate priority %ld\n", 
             new_obj_priority, next_to_evict_pri);
        #endif
               
        if (new_obj_priority < next_to_evict_pri) {
          // The new object would be immediately evicted, so don't bother inserting
          should_insert = false;
        } else {
        }
      } else {
        WARN("WARNING: No eviction candidate found but cache needs eviction\n");
      }
    }
    
    if (should_insert) {
      #if ENABLE_DETAILED_LOGGING
      INFO("INSERTING: obj %lu\n", req->obj_id);
      #endif
      
      // Standard eviction to make room
      while ((cache->get_occupied_byte(cache) + req->obj_size + cache->obj_md_size) > cache->cache_size) {
        cache_obj_t *to_evict = BeladySize_to_evict(cache, req);
        cache->evict(cache, req);
      }
      if (req->obj_size == 0) {
        WARN("WARNING: obj %lu has size 0, skipping insertion\n", req->obj_id);
        exit(1);
      }
      cache->insert(cache, req);
      #if ENABLE_DETAILED_LOGGING
      INFO("INSERTED: obj %lu, new cache size %ld/%ld, n_obj %ld\n", 
           req->obj_id, cache->get_occupied_byte(cache), cache->cache_size, cache->n_obj);
      #endif
    }
  }

  if (cache->prefetcher && cache->prefetcher->prefetch) {
    cache->prefetcher->prefetch(cache, req);
  }
  
  return hit;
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
static cache_obj_t *BeladySize_find(cache_t *cache, const request_t *req,
                                const bool update_cache) {
  BeladySize_params_t *params = cache->eviction_params;
  cache_obj_t *cached_obj = cache_find_base(cache, req, update_cache);

  if (!update_cache) return cached_obj;

  if (cached_obj == NULL) {
    return NULL;
  }

  cached_obj->Belady.next_access_vtime = req->next_access_vtime;
  // Use max(obj_size, 1) to handle zero-sized objects
  int64_t size_for_priority = req->obj_size > 0 ? req->obj_size : 1;
  pqueue_pri_t pri = {.pri = req->next_access_vtime * size_for_priority};
  
  // Add detailed logging for zero priority
  if (pri.pri == 0) {
    ERROR("ZERO PRIORITY DETECTED in find: obj_id %lu, obj_size %ld, next_access_vtime %ld, size_for_priority %ld, calculated priority %ld - EXITING",
          req->obj_id, req->obj_size, req->next_access_vtime, size_for_priority, pri.pri);
    exit(1);
  }
  
  pqueue_change_priority(params->pq, pri,
                         (pq_node_t *)(cached_obj->Belady.pq_node));
  DEBUG_ASSERT(
      ((pq_node_t *)hashtable_find(cache->hashtable, req)->Belady.pq_node)
          ->pri.pri == req->next_access_vtime * size_for_priority);

#if defined(EVICT_IMMEDIATELY_IF_NO_FUTURE_ACCESS)
  if (req->next_access_vtime == INT64_MAX) {
    BeladySize_evict(cache, req);
  }
#endif

  return cached_obj;
}

/**
 * @brief insert an object into the cache,
 * update the hash table and cache metadata
 * this function assumes the cache has enough space
 * and eviction is not part of this function
 *
 * @param cache
 * @param req
 * @return the inserted object
 */
static cache_obj_t *BeladySize_insert(cache_t *cache, const request_t *req) {
  BeladySize_params_t *params = cache->eviction_params;

  if (req->next_access_vtime == -1) {
    ERROR("next access time is -1, please use INT64_MAX instead");
  }

  cache_obj_t *cached_obj = cache_insert_base(cache, req);

  pq_node_t *node = my_malloc(pq_node_t);
  node->obj_id = req->obj_id;
  // Use max(obj_size, 1) to handle zero-sized objects
  int64_t size_for_priority = req->obj_size > 0 ? req->obj_size : 1;
  node->pri.pri = req->next_access_vtime * size_for_priority;

  pqueue_insert(params->pq, (void *)node);
  cached_obj->Belady.pq_node = node;
  cached_obj->Belady.next_access_vtime = req->next_access_vtime;

  DEBUG_ASSERT(
      ((pq_node_t *)hashtable_find(cache->hashtable, req)->Belady.pq_node)
          ->pri.pri == req->next_access_vtime * size_for_priority);

#if defined(EVICT_IMMEDIATELY_IF_NO_FUTURE_ACCESS)
  if (req->next_access_vtime == INT64_MAX) {
    BeladySize_evict(cache, req);
  }
#endif

  return cached_obj;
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
static cache_obj_t *BeladySize_to_evict(cache_t *cache, __attribute__((unused))
                                                    const request_t *req) {
  BeladySize_params_t *params = cache->eviction_params;
  pq_node_t *node = (pq_node_t *)pqueue_peek(params->pq);
  return hashtable_find_obj_id(cache->hashtable, node->obj_id);
}

/**
 * @brief evict an object from the cache
 * it needs to call cache_evict_base before returning
 * which updates some metadata such as n_obj, occupied size, and hash table
 *
 * @param cache
 * @param req not used
 */
static void BeladySize_evict(cache_t *cache,
                         __attribute__((unused)) const request_t *req) {
  BeladySize_params_t *params = cache->eviction_params;
  pq_node_t *node = (pq_node_t *)pqueue_pop(params->pq);

  cache_obj_t *obj_to_evict =
      hashtable_find_obj_id(cache->hashtable, node->obj_id);
  DEBUG_ASSERT(node == obj_to_evict->Belady.pq_node);

  obj_to_evict->Belady.pq_node = NULL;
  my_free(sizeof(pq_node_t), node);

  cache_evict_base(cache, obj_to_evict, true);
}

static void BeladySize_remove_obj(cache_t *cache, cache_obj_t *obj) {
  BeladySize_params_t *params = cache->eviction_params;
  DEBUG_ASSERT(obj != NULL);

  if (obj->Belady.pq_node != NULL) {
    /* if it is NULL, it means we have deleted the entry in pq before this */
    pqueue_remove(params->pq, obj->Belady.pq_node);
    my_free(sizeof(pq_node_t), obj->Belady.pq_node);
    obj->Belady.pq_node = NULL;
  }

  cache_remove_obj_base(cache, obj, true);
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
static bool BeladySize_remove(cache_t *cache, const obj_id_t obj_id) {
  cache_obj_t *obj = hashtable_find_obj_id(cache->hashtable, obj_id);
  if (obj == NULL) {
    return false;
  }

  BeladySize_remove_obj(cache, obj);
  return true;
}

#ifdef __cplusplus
}
#endif
