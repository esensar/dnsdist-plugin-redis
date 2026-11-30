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
#include "redis-kvs.hh"

RedisKVStore::RedisKVStore(const std::shared_ptr<RedisClient>& redisClient, std::optional<std::string> lookupAction, std::optional<std::string> dataName, const std::optional<std::vector<std::string>>& rawArgs, const std::optional<std::vector<std::string>>& rawExistsArgs, bool copyCacheEnabled, unsigned int copyCacheTtl, std::shared_ptr<GenericCacheInterface<std::string, std::optional<LuaAny>>> resultCache, std::shared_ptr<GenericFilterInterface<std::string>> negativeCache, std::shared_ptr<GenericFilterInterface<std::string>> copyCacheFilter, std::shared_ptr<RedisStats> stats) :
  d_stats(stats)
{
  std::unique_ptr<RedisLookupAction> command;
  if (lookupAction && !boost::iequals(lookupAction.value(), "get")) {
    if (!dataName && !boost::iequals(lookupAction.value(), "raw")) {
      throw std::runtime_error("Option 'dataName' is required for lookup action " + lookupAction.value());
    }
    if (boost::iequals(lookupAction.value(), "hget")) {
      command = std::make_unique<RedisHGetLookupAction>(dataName.value());
    }
    else if (boost::iequals(lookupAction.value(), "sismember")) {
      command = std::make_unique<RedisSIsMemberLookupAction>(dataName.value());
    }
    else if (boost::iequals(lookupAction.value(), "raw")) {
      if (!rawArgs) {
        throw std::runtime_error("Option 'rawArgs' is required for lookup action " + lookupAction.value());
      }
      command = std::make_unique<RedisRawLookupAction>(rawArgs.value(), rawExistsArgs);
    }
    else {
      throw std::runtime_error("Unknown lookup action: " + lookupAction.value());
    }
  }
  else {
    if (dataName) {
      command = std::make_unique<RedisGetLookupAction>(dataName.value());
    }
    else {
      command = std::make_unique<RedisGetLookupAction>();
    }
  }
  d_redis = std::make_unique<RedisKVClient>(redisClient, std::move(command), stats);
  if (negativeCache) {
    d_redis = std::make_unique<NegativeCachingRedisClient>(std::move(d_redis), negativeCache);
  }
  if (resultCache) {
    d_redis = std::make_unique<ResultCachingRedisClient>(std::move(d_redis), resultCache);
  }
  if (copyCacheEnabled) {
    if (copyCacheFilter) {
      d_redis = std::make_unique<FilteringCopyCachingRedisClient>(std::move(d_redis), copyCacheTtl, copyCacheFilter);
    }
    else {
      d_redis = std::make_unique<CopyCachingRedisClient>(std::move(d_redis), copyCacheTtl);
    }
  }
}

bool RedisKVStore::reload()
{
  return true;
}

bool RedisKVStore::getValue(const std::string& key, std::string& value)
{
  auto result = d_redis->getValue(key, value);
  if (result) {
    d_stats->d_successfulLookups += 1;
  }
  else {
    d_stats->d_failedLookups += 1;
  }
  return result;
}

bool RedisKVStore::keyExists(const std::string& key)
{
  auto result = d_redis->keyExists(key);
  if (result) {
    d_stats->d_successfulLookups += 1;
  }
  else {
    d_stats->d_failedLookups += 1;
  }
  return result;
}
