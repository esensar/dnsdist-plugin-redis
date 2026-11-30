Redis
~~~~~

.. class:: RedisClient

  .. versionadded:: 2.2.0

  .. method:: get(key)

    Returns the (string) value of a key in Redis, if it exists (GET command).

    :param str key: Key to look up.
    :returns: The string value.

  .. method:: exists(key)

    Checks if the given key exists in Redis (EXISTS command).

    :param str key: Key to look up.
    :returns: true if the key exists, false otherwise.

  .. method:: hget(hash_key, key)

    Returns the value of a field in the hash stored at hash_key in Redis, if it exists (HGET command).

    :param str hash_key: Key the hash is stored at.
    :param str key: Field in hash to look up.
    :returns: The string value.

  .. method:: hmget(hash_key, keys)

    Returns the value of fields in the hash stored at hash_key in Redis, if it exists (HMGET command).

    :param str hash_key: Key the hash is stored at.
    :param list keys: Fields in hash to look up.
    :returns: The values of keys.

  .. method:: hgetall(hash_key)

    Returns the table of all values in the hash stored at hash_key in Redis, if it exists (HGETALL command).

    :param str hash_key: Key the hash is stored at.
    :returns: A Lua table representing all values of the hash.

  .. method:: hexists(hash_key, key)

    Checks if the given field exists in hash stored at hash_key in Redis (HEXISTS command).

    :param str hash_key: Key the hash is stored at.
    :param str key: Field in hash to look up.
    :returns: true if the field exists, false otherwise.

.. function:: newRedisClient(url)

  .. versionadded:: 2.2.0

  Creates a new Redis client, connecting to the instance at the provided url.

  :param string url: URL to the Redis instance.
  :returns:  The :class:`RedisClient` object

.. function:: newRedisKVStore(redis[, options]) -> KeyValueStore

  .. versionadded:: 2.2.0

  Return a new KeyValueStore object associated to the provided Redis client. The client can be created using :func:`newRedisClient`.

  :param RedisClient redis: The reference to an existing Redis client created with :func:`newRedisClient`.
  :param table options: A table with key: value pairs with options.

  Options:

  * ``lookupAction``: str - Command to use when looking up keys in Redis. Check below for supported lookup actions.
  * ``dataName``: str - Additional value with different behavior depending on the lookup action.
  * ``rawArgs``: str-or-list - List of strings used as a Redis command, using '{}' as a placeholder for the key.
  * ``rawExistsArgs``: str-or-list - List of strings used as a Redis command, for checking if a key exists, using '{}' as a placeholder for the key.
  * ``copyCacheEnabled``: bool - Whether to use the copy cache. Copy cache preloads related data from Redis and uses cached data until TTL expires.
  * ``copyCacheTtl``: int - TTL of the copy cache.
  * ``copyCacheFilter``: GenericCache - Generic cache instance to use in place of copy cache, to support usage as a filter.
  * ``resultCache``: GenericCache - Generic cache instance to use to store Redis results.
  * ``negativeCacche``: GenericCache - Generic cache instance to use to store keys that are known to not be present.

  Lookup actions:

  * ``get``: str - The default lookup action. Uses Redis GET command to look up keys. ``dataName`` can be used to define a prefix to be added to all keys before looking up.
  * ``hget``: str - Uses Redis HGET command to look up keys as fields of a hash. ``dataName`` is required for this action and defines the key hash is stored at.
