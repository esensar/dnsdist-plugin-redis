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
  setupLuaBindingsCache(luaCtx);
  setupLuaBindingsRedis(luaCtx);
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
