/*
 * This file is part of dnsdist redis plugin.
 * Copyright -- Quad9
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of version 2 of the GNU General Public License as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses/>.
 */

#include <iostream>

#include "dnsdist-lua-types.hh"
#include "dnsdist-kv-types.hh"
#include "dnsdist-plugins.hh"
#include "redis.hh"
#include "redis-kvs.hh"
#include "generic-cache-interface.hh"
#include "generic-cache.hh"

using cache_t = GenericCacheInterface<std::string, std::optional<LuaAny>>;

/**
 * getOptionalValue(vars, key, value)
 *
 * Attempts to extract value for key in vars.
 * Erases the key from vars.
 *
 * returns: -1 if type wasn't compatible, 0 if not found or number of element(s) found
 */
template <class G, class T, class V>
static inline int getOptionalValue(std::optional<V>& vars, const std::string& key, T& value, bool warnOnWrongType = true)
{
  /* nothing found, nothing to return */
  if (!vars) {
    return 0;
  }

  if (vars->count(key)) {
    try {
      value = boost::get<G>((*vars)[key]);
    }
    catch (const boost::bad_get& e) {
      /* key is there but isn't compatible */
      if (warnOnWrongType) {
        std::cerr << "Invalid type for key '" << key << "' - ignored" << std::endl;
        vars->erase(key);
      }
      return -1;
    }
  }
  return vars->erase(key);
}

template <class V>
static inline void checkAllParametersConsumed(const std::string& func, const std::optional<V>& vars)
{
  /* no vars */
  if (!vars) {
    return;
  }
  for (const auto& [key, value] : *vars) {
    std::cerr << func << ": Unknown key '" << key << "' given - ignored" << std::endl;
  }
}

static std::optional<dnsdist::plugins::Error> configurationDone()
{
  std::cerr << __PRETTY_FUNCTION__ << std::endl;
  return std::nullopt;
}

static void regularMaintenance()
{
  std::cerr << __PRETTY_FUNCTION__ << std::endl;
}

static void unloading()
{
  std::cerr << __PRETTY_FUNCTION__ << std::endl;
}

static void addLuaBindings([[maybe_unused]] LuaContext& luaCtx, [[maybe_unused]] bool client)
{
  std::cerr << __PRETTY_FUNCTION__ << std::endl;
  luaCtx.writeFunction("newRedisClient", [client](const std::string& url) {
    if (client) {
      return std::shared_ptr<RedisClient>(nullptr);
    }

    return std::make_shared<RedisClient>(url);
  });

  luaCtx.registerFunction<std::string (std::shared_ptr<RedisClient>::*)(const std::string&)>("get", [](std::shared_ptr<RedisClient>& rc, const std::string& key) {
    std::string result;
    if (!rc) {
      return result;
    }

    auto reply = RedisGetCommand{}(*rc, key);

    if (reply->ok()) {
      result = reply->getValue();
    }

    return result;
  });

  luaCtx.registerFunction<bool (std::shared_ptr<RedisClient>::*)(const std::string&)>("exists", [](std::shared_ptr<RedisClient>& rc, const std::string& key) {
    if (!rc) {
      return false;
    }

    auto reply = RedisExistsCommand{}(*rc, key);

    if (reply->ok()) {
      return reply->getValue();
    }

    return false;
  });

  luaCtx.registerFunction<std::string (std::shared_ptr<RedisClient>::*)(const std::string&, const std::string&)>("hget", [](std::shared_ptr<RedisClient>& rc, const std::string& hash_key, const std::string& key) {
    std::string result;
    if (!rc) {
      return result;
    }

    auto reply = RedisHGetCommand{}(*rc, hash_key, key);

    if (reply->ok()) {
      result = reply->getValue();
    }

    return result;
  });

  luaCtx.registerFunction<bool (std::shared_ptr<RedisClient>::*)(const std::string&, const std::string&)>("hexists", [](std::shared_ptr<RedisClient>& rc, const std::string& hash_key, const std::string& key) {
    if (!rc) {
      return false;
    }

    auto reply = RedisHExistsCommand{}(*rc, hash_key, key);

    if (reply->ok()) {
      return reply->getValue();
    }

    return false;
  });

  luaCtx.writeFunction("newRedisKVStore", [client](const std::shared_ptr<RedisClient>& redisClient, std::optional<LuaAssociativeTable<boost::variant<std::string, bool, LuaArray<std::string>>>> vars) {
    if (client) {
      return std::shared_ptr<KeyValueStore>(nullptr);
    }

    std::optional<std::string> lookupAction;
    std::optional<std::string> dataName;
    getOptionalValue<std::string>(vars, "dataName", dataName);
    getOptionalValue<std::string>(vars, "lookupAction", lookupAction);

    checkAllParametersConsumed("newRedisKVStore", vars);

    std::string uniqueId = "url=" + redisClient->getUrl().to_string() + ",action=" + lookupAction.value_or("GET") + ",data-name=" + dataName.value_or("") + ",";
    std::string labels = "redis-server=" + redisClient->getUrl().host + ":" + std::to_string(redisClient->getUrl().port) + ",redis-action=" + lookupAction.value_or("GET") + ",data-name=" + dataName.value_or("");
    std::shared_ptr<RedisStats> stats = std::make_shared<RedisStats>(labels);

    /* dnsdist::configuration::updateRuntimeConfiguration([uniqueId, &stats](dnsdist::configuration::RuntimeConfiguration& config) { */
    /*   // TODO: Handle stats in a plugin */
    /*   /1* if (config.d_redisStats.count(uniqueId) > 0) { *1/ */
    /*   /1*   throw std::runtime_error("Duplicate redis instance. Combination of arguments has to be unique!"); *1/ */
    /*   /1* } *1/ */
    /*   /1* config.d_redisStats.emplace(uniqueId, std::shared_ptr(stats)); *1/ */
    /* }); */

    return std::shared_ptr<KeyValueStore>(new RedisKVStore(redisClient, lookupAction, dataName, stats));
  });

  luaCtx.writeFunction("newObjectCache", [](const std::string& name, std::optional<LuaAssociativeTable<boost::variant<bool, std::string>>> vars) {
    unsigned int shardCount{1};
    unsigned int ttl{100};
    unsigned int maxEntries{100};
    unsigned int lruDeleteUpTo{0};
    bool ttlEnabled{false};
    bool lruEnabled{false};
    getOptionalValue<bool>(vars, "ttlEnabled", ttlEnabled);
    getOptionalValue<bool>(vars, "lruEnabled", lruEnabled);
    getOptionalIntegerValue<unsigned int>("newObjectCache", vars, "shardCount", shardCount);
    getOptionalIntegerValue<unsigned int>("newObjectCache", vars, "maxEntries", maxEntries);
    getOptionalIntegerValue<unsigned int>("newObjectCache", vars, "lruDeleteUpTo", lruDeleteUpTo);
    getOptionalIntegerValue<unsigned int>("newObjectCache", vars, "ttl", ttl);

    auto cache = std::shared_ptr<cache_t>(new GenericCache<std::string, std::optional<LuaAny>>({.d_ttlEnabled = ttlEnabled, .d_ttl = ttl, .d_lruEnabled = lruEnabled, .d_shardCount = shardCount, .d_maxEntries = maxEntries, .d_lruDeleteUpTo = lruDeleteUpTo}));

    dnsdist::configuration::updateRuntimeConfiguration([name, &cache](dnsdist::configuration::RuntimeConfiguration& config) {
      if (config.d_caches.count(name) > 0) {
        throw std::runtime_error("Duplicate cache name: " + name);
      }
      config.d_caches.emplace(name, cache);
    });
    return cache;
  });

  luaCtx.registerFunction<std::optional<LuaAny> (std::shared_ptr<cache_t>::*)(const std::string&)>("get", [](std::shared_ptr<cache_t>& cache, const std::string& key) {
    std::optional<LuaAny> result{std::nullopt};
    if (!cache) {
      return result;
    }

    cache->getValue(key, result);
    return result;
  });

  luaCtx.registerFunction<bool (std::shared_ptr<cache_t>::*)(const std::string&)>("remove", [](std::shared_ptr<cache_t>& cache, const std::string& key) {
    if (!cache) {
      return false;
    }

    return cache->remove(key);
  });

  luaCtx.registerFunction<bool (std::shared_ptr<cache_t>::*)(const std::string&)>("contains", [](std::shared_ptr<cache_t>& cache, const std::string& key) {
    if (!cache) {
      return false;
    }

    return cache->contains(key);
  });

  luaCtx.registerFunction<void (std::shared_ptr<cache_t>::*)(const std::string&, std::optional<LuaAny>)>("insert", [](std::shared_ptr<cache_t>& cache, const std::string& key, std::optional<LuaAny> value) {
    if (!cache) {
      return;
    }

    cache->insert(key, std::move(value));
  });

  luaCtx.registerFunction<void (std::shared_ptr<cache_t>::*)(const std::string&)>("insertKey", [](std::shared_ptr<cache_t>& cache, const std::string& key) {
    if (!cache) {
      return;
    }

    cache->insertKey(key);
  });

  luaCtx.registerFunction<void (std::shared_ptr<cache_t>::*)(const int&)>("purgeExpired", [](std::shared_ptr<cache_t>& cache, const int& upTo) {
    if (!cache) {
      return;
    }

    auto time = time_t(nullptr);
    cache->purgeExpired(upTo, time);
  });

  luaCtx.registerFunction<void (std::shared_ptr<cache_t>::*)(std::optional<int>)>("expunge", [](std::shared_ptr<cache_t>& cache, std::optional<int> upTo) {
    if (!cache) {
      return;
    }

    if (upTo) {
      cache->expunge(upTo.value());
    }
    else {
      cache->expunge();
    }
  });
}

struct RedisPlugin
{
  RedisPlugin() noexcept
  {
    const dnsdist::plugins::PluginDescription redisPluginDescription{
      .d_addLuaBindings = addLuaBindings,
      .d_configurationDone = configurationDone,
      .d_maintenance = regularMaintenance,
      .d_destroy = unloading,
    };
    auto error = dnsdist::plugins::registerNewPlugin("redis", redisPluginDescription);
    if (error.has_value()) {
      std::cerr << "Error registering the redis plugin: " << error.value() << std::endl;
    }
  }
};

static const RedisPlugin s_plugin;
