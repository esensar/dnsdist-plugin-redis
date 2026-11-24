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

  Lookup actions:

  * ``get``: str - The default lookup action. Uses Redis GET command to look up keys. ``dataName`` can be used to define a prefix to be added to all keys before looking up.
  * ``hget``: str - Uses Redis HGET command to look up keys as fields of a hash. ``dataName`` is required for this action and defines the key hash is stored at.
