# Rate Limiter

A thread-safe rate limiter in C++ that allows at most N requests per second.

Requires a C++17 compiler. Build with `-pthread`.

## Usage

```cpp
RateLimiter limiter(10); // 10 requests per second

if (limiter.allowRequest()) {
    // call the channel API
}
```

## Approach

I keep the timestamps of allowed requests in a queue (`std::deque`). On every call:

1. Remove timestamps older than 1 second.
2. If fewer than N are left, add the current time and return `true`.
3. Otherwise return `false`.

This is a sliding window, so there are never more than N allowed requests in any 1-second period.
I didn't use a fixed window (a counter that resets every second) because it can allow 2N requests
around the boundary, e.g. N requests at 0.9s and another N at 1.1s.

## Thread safety

`allowRequest()` locks a `std::mutex` (using `std::lock_guard`) for the whole function, so only one
thread at a time can check and update the queue. The check ("are there fewer than N?") and the
update (adding the timestamp) have to happen together. If they were separate, two threads could
both see N-1 requests and both get allowed.

The current time is also read while holding the lock, so timestamps go into the queue in order.

I thought about using `std::atomic` instead of a lock, but the count and the timestamps need to be
updated together, so a mutex is much simpler. The locked part is very small, so contention
shouldn't be a problem at API-call rates.

I used `std::chrono::steady_clock` instead of `system_clock` because it isn't affected by system
clock changes.

## Things I wasn't sure about

- **Fixed or sliding window**: "current second" could mean the calendar second. I went with a
  sliding window because it's stricter and is safe under either meaning.
- **Multiple servers**: this only works inside one process. If several instances call the same
  channel, the limit would need to be shared, e.g. using Redis.
- **Waiting vs rejecting**: the task asks for true/false, so it never blocks. Some callers might
  want to wait for a free slot instead.
- **Network delay**: requests can arrive at the channel closer together than we sent them, so in
  production I'd set N a bit below the channel's actual limit.
- **One limiter per channel**: each channel has its own limit, so I'd create one limiter per channel.
