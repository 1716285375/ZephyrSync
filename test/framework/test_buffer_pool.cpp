#include <gtest/gtest.h>
#include "framework/platform/io/buffer_pool.h"

using namespace zephyr;

TEST(BufferPool, AcquireReturnsValidLease) {
    platform::io::BufferPool pool(4, 1200);
    EXPECT_EQ(pool.available(), 4u);
    EXPECT_EQ(pool.total(), 4u);

    auto r = pool.acquire();
    ASSERT_TRUE(r.is_ok());
    auto lease = std::move(r.value());
    EXPECT_TRUE(lease.is_valid());
    EXPECT_NE(lease.get(), nullptr);
    EXPECT_EQ(lease->capacity(), 1200u);
    EXPECT_EQ(lease->size(), 0u);
    EXPECT_EQ(pool.available(), 3u);
}

TEST(BufferPool, LeaseReturnsBufferOnDestruction) {
    platform::io::BufferPool pool(2, 512);
    EXPECT_EQ(pool.available(), 2u);

    {
        auto r = pool.acquire();
        ASSERT_TRUE(r.is_ok());
        auto a = std::move(r.value());
        EXPECT_EQ(pool.available(), 1u);

        auto r2 = pool.acquire();
        ASSERT_TRUE(r2.is_ok());
        auto b = std::move(r2.value());
        EXPECT_EQ(pool.available(), 0u);
    }
    // Both leases out of scope → buffers returned
    EXPECT_EQ(pool.available(), 2u);
}

TEST(BufferPool, MoveAssignReturnsOldBuffer) {
    platform::io::BufferPool pool(2, 256);

    auto r1 = pool.acquire();
    ASSERT_TRUE(r1.is_ok());
    auto a = std::move(r1.value());

    auto r2 = pool.acquire();
    ASSERT_TRUE(r2.is_ok());
    auto b = std::move(r2.value());

    EXPECT_EQ(pool.available(), 0u);

    // Move b into a — a's old buffer should be returned first
    a = std::move(b);
    EXPECT_EQ(pool.available(), 1u);  // a's old buffer returned
    EXPECT_TRUE(a.is_valid());
    EXPECT_FALSE(b.is_valid());
}

TEST(BufferPool, ExhaustedReturnsError) {
    platform::io::BufferPool pool(1, 64);

    auto r1 = pool.acquire();
    ASSERT_TRUE(r1.is_ok());
    auto a = std::move(r1.value());

    auto r2 = pool.acquire();
    ASSERT_TRUE(r2.is_err());
}

TEST(BufferPool, BufferRoundTrip) {
    platform::io::BufferPool pool(2, 128);

    // Acquire, write data, release
    {
        auto r = pool.acquire();
        ASSERT_TRUE(r.is_ok());
        auto lease = std::move(r.value());
        const char* msg = "pool-data";
        lease->copy_from(std::span<const std::byte>(
            reinterpret_cast<const std::byte*>(msg), 9));
        EXPECT_EQ(lease->size(), 9u);
    }

    // Acquire again — should get a clean buffer (size reset)
    {
        auto r = pool.acquire();
        ASSERT_TRUE(r.is_ok());
        auto lease = std::move(r.value());
        EXPECT_EQ(lease->size(), 0u);  // cleared on return
        EXPECT_EQ(lease->capacity(), 128u);
    }
}

TEST(BufferPool, MoveConstruct) {
    platform::io::BufferPool pool(1, 64);

    auto r = pool.acquire();
    ASSERT_TRUE(r.is_ok());
    auto a = std::move(r.value());

    // Move construct b from a
    auto b = std::move(a);
    EXPECT_TRUE(b.is_valid());
    EXPECT_FALSE(a.is_valid());
    EXPECT_EQ(pool.available(), 0u);
}

TEST(BufferPool, DefaultLeaseIsInvalid) {
    platform::io::BufferLease lease;
    EXPECT_FALSE(lease.is_valid());
    EXPECT_EQ(lease.get(), nullptr);
}

TEST(BufferPool, SteadyStateReuse) {
    // Simulate steady-state: acquire → use → release, 1000 times
    platform::io::BufferPool pool(8, 256);

    for (int i = 0; i < 1000; ++i) {
        auto r = pool.acquire();
        ASSERT_TRUE(r.is_ok());
        auto lease = std::move(r.value());
        lease->set_size(64);  // pretend we wrote 64 bytes
        // lease goes out of scope → returned to pool
    }
    EXPECT_EQ(pool.available(), 8u);
}
