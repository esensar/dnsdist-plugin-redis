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
#include "redis-plugin-lua-bindings.hh"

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
  setupLuaBindingsRedis(luaCtx, client);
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
