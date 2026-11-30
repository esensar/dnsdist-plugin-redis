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
#include "redis-plugin-lua-bindings.hh"
#include "dnsdist-lua-types.hh"
#include "redis-kvs.hh"

void setupLuaBindingsRedis(LuaContext& luaCtx, bool client)
{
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

  luaCtx.registerFunction<LuaArray<std::optional<std::string>> (std::shared_ptr<RedisClient>::*)(const std::string&, const LuaArray<std::string>&)>("hmget", [](std::shared_ptr<RedisClient>& rc, const std::string& hash_key, const LuaArray<std::string>& fields) {
    if (!rc) {
      return LuaArray<std::optional<std::string>>();
    }

    auto reply = RedisHMGetCommand{}(*rc, hash_key, fields);

    if (reply->ok()) {
      return reply->getValue();
    }

    return LuaArray<std::optional<std::string>>();
  });

  luaCtx.registerFunction<LuaAssociativeTable<std::string> (std::shared_ptr<RedisClient>::*)(const std::string&)>("hgetall", [](std::shared_ptr<RedisClient>& rc, const std::string& hash_key) {
    if (!rc) {
      return LuaAssociativeTable<std::string>();
    }

    auto reply = RedisHGetAllCommand{}(*rc, hash_key);

    if (reply->ok()) {
      return reply->getValue();
    }

    return LuaAssociativeTable<std::string>();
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

  luaCtx.registerFunction<bool (std::shared_ptr<RedisClient>::*)(const std::string&, const std::string&)>("sismember", [](std::shared_ptr<RedisClient>& rc, const std::string& set_key, const std::string& key) {
    if (!rc) {
      return false;
    }

    auto reply = RedisSIsMemberCommand{}(*rc, set_key, key);

    if (reply->ok()) {
      return reply->getValue();
    }

    return false;
  });

  luaCtx.registerFunction<std::optional<LuaAny> (std::shared_ptr<RedisClient>::*)(const LuaArray<std::string>&)>("raw", [](std::shared_ptr<RedisClient>& rc, const LuaArray<std::string>& raw_command) {
    std::vector<std::string> command{raw_command.size()};
    for (size_t i = 0; i < raw_command.size(); ++i) {
      command[i] = raw_command[i].second;
    }
    std::optional<LuaAny> result = std::nullopt;
    if (!rc) {
      return result;
    }

    auto reply = RedisRawCommand{}(*rc, raw_command);

    if (reply->ok()) {
      result = reply->getValue();
    }

    return result;
  });

  luaCtx.writeFunction("newRedisKVStore", [client](const std::shared_ptr<RedisClient>& redisClient, std::optional<LuaAssociativeTable<boost::variant<std::string, bool, std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>>, LuaArray<std::string>>>> vars) {
    if (client) {
      return std::shared_ptr<KeyValueStore>(nullptr);
    }

    std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>> resultCache;
    std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>> negativeCache;
    std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>> copyCacheFilter;
    bool copyCacheEnabled{false};
    unsigned int copyCacheTtl{0};
    std::optional<std::string> lookupAction;
    std::optional<std::string> dataName;
    getOptionalValue<std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>>>(vars, "resultCache", resultCache);
    getOptionalValue<std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>>>(vars, "negativeCache", negativeCache);
    getOptionalValue<bool>(vars, "copyCacheEnabled", copyCacheEnabled);
    getOptionalValue<std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>>>(vars, "copyCacheFilter", copyCacheFilter);
    getOptionalIntegerValue<unsigned int>("newRedisKVStore", vars, "copyCacheTtl", copyCacheTtl);
    std::optional<LuaArray<std::string>> rawArgsInput;
    std::optional<LuaArray<std::string>> rawExistsArgsInput;
    getOptionalValue<std::string>(vars, "dataName", dataName);
    getOptionalValue<std::string>(vars, "lookupAction", lookupAction);
    getOptionalValue<LuaArray<std::string>>(vars, "rawArgs", rawArgsInput);
    getOptionalValue<LuaArray<std::string>>(vars, "rawExistsArgs", rawExistsArgsInput);

    checkAllParametersConsumed("newRedisKVStore", vars);

    std::optional<std::vector<std::string>> rawArgs;
    std::optional<std::vector<std::string>> rawExistsArgs;

    if (rawArgsInput) {
      auto rawInput = rawArgsInput.value();
      rawArgs = std::vector<std::string>();
      rawArgs->reserve(rawInput.size());
      for (const auto& value : rawInput) {
        rawArgs->emplace_back(value.second);
      }
    }

    if (rawExistsArgsInput) {
      auto rawInput = rawExistsArgsInput.value();
      rawExistsArgs = std::vector<std::string>();
      rawExistsArgs->reserve(rawInput.size());
      for (const auto& value : rawInput) {
        rawExistsArgs->emplace_back(value.second);
      }
    }

    std::string uniqueId = "url=" + redisClient->getUrl().to_string() + ",action=" + lookupAction.value_or("GET") + ",data-name=" + dataName.value_or("") + ",copy-cache=" + (copyCacheEnabled ? "true" : "false") + ",";
    std::string labels = "redis-server=" + redisClient->getUrl().host + ":" + std::to_string(redisClient->getUrl().port) + ",redis-action=" + lookupAction.value_or("GET") + ",data-name=" + dataName.value_or("") + ",copy-cache=" + (copyCacheEnabled ? "true" : "false");

    std::shared_ptr<RedisStats> stats = std::make_shared<RedisStats>(labels);

    /* dnsdist::configuration::updateRuntimeConfiguration([uniqueId, &stats](dnsdist::configuration::RuntimeConfiguration& config) { */
    /*   // TODO: Handle stats in a plugin */
    /*   /1* if (config.d_redisStats.count(uniqueId) > 0) { *1/ */
    /*   /1*   throw std::runtime_error("Duplicate redis instance. Combination of arguments has to be unique!"); *1/ */
    /*   /1* } *1/ */
    /*   /1* config.d_redisStats.emplace(uniqueId, std::shared_ptr(stats)); *1/ */
    /* }); */

    return std::shared_ptr<KeyValueStore>(new RedisKVStore(redisClient, lookupAction, dataName, rawArgs, rawExistsArgs, copyCacheEnabled, copyCacheTtl, resultCache, negativeCache, copyCacheFilter, stats));
  });
}
