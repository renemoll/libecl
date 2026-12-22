/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2025 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#include "libecl/containers/queue_spsc.hpp"

#include <optional>
#include <type_traits>
#include <utility>

#include "catch2/catch_test_macros.hpp"

using namespace libecl::containers;

namespace {

enum Method
{
	DefaultConstructed,
	CopyConstructed,
	MoveConstructed,
	ValueConstructed,
	MovedFrom,
	CopyAssigned,
	ValueAssigned,
	MoveAssigned,
};

class DefaultConstructible
{
public:
	DefaultConstructible() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit DefaultConstructible(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	DefaultConstructible(const DefaultConstructible& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::CopyConstructed}
	{
	}

	DefaultConstructible& operator=(const DefaultConstructible& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::CopyAssigned;
		return *this;
	}

	DefaultConstructible(DefaultConstructible&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::MoveConstructed}
	{
		rhs.m_method = Method::MovedFrom;
	}

	DefaultConstructible& operator=(DefaultConstructible&& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::MoveAssigned;
		rhs.m_method = Method::MovedFrom;
		return *this;
	}

	int m_value;
	Method m_method;
};

class ExplicitConstructible
{
public:
	explicit ExplicitConstructible(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	ExplicitConstructible(const ExplicitConstructible& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::CopyConstructed}
	{
	}

	ExplicitConstructible& operator=(const ExplicitConstructible& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::CopyAssigned;
		return *this;
	}

	ExplicitConstructible(ExplicitConstructible&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::MoveConstructed}
	{
		rhs.m_method = Method::MovedFrom;
	}

	ExplicitConstructible& operator=(ExplicitConstructible&& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::MoveAssigned;
		rhs.m_method = Method::MovedFrom;
		return *this;
	}

	int m_value;
	Method m_method;
};

class CopyableOnly
{
public:
	CopyableOnly() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit CopyableOnly(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	CopyableOnly(const CopyableOnly& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::CopyConstructed}
	{
	}

	CopyableOnly& operator=(const CopyableOnly& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::CopyAssigned;
		return *this;
	}

	CopyableOnly(CopyableOnly&&) = delete;
	CopyableOnly& operator=(CopyableOnly&&) = delete;

	int m_value;
	Method m_method;
};

class MoveableOnly
{
public:
	MoveableOnly() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit MoveableOnly(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	MoveableOnly(const MoveableOnly&) = delete;
	MoveableOnly& operator=(const MoveableOnly&) = delete;

	MoveableOnly(MoveableOnly&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::MoveConstructed}
	{
		rhs.m_method = Method::MovedFrom;
	}

	MoveableOnly& operator=(MoveableOnly&& rhs) noexcept
	{
		m_value = rhs.m_value;
		m_method = Method::MoveAssigned;
		rhs.m_method = Method::MovedFrom;
		return *this;
	}

	int m_value;
	Method m_method;
};

class NonCopyableNonMovable
{
public:
	NonCopyableNonMovable() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit NonCopyableNonMovable(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	NonCopyableNonMovable(const NonCopyableNonMovable&) = delete;
	NonCopyableNonMovable& operator=(const NonCopyableNonMovable&) = delete;
	NonCopyableNonMovable(NonCopyableNonMovable&&) = delete;
	NonCopyableNonMovable& operator=(NonCopyableNonMovable&&) = delete;

	int m_value;
	Method m_method;
};

class CopyConstructibleOnly
{
public:
	CopyConstructibleOnly() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit CopyConstructibleOnly(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	CopyConstructibleOnly(const CopyConstructibleOnly& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::CopyConstructed}
	{
	}

	CopyConstructibleOnly& operator=(const CopyConstructibleOnly&) = delete;
	CopyConstructibleOnly(CopyConstructibleOnly&&) = delete;
	CopyConstructibleOnly& operator=(CopyConstructibleOnly&&) = delete;

	int m_value;
	Method m_method;
};

class MoveConstructibleOnly
{
public:
	MoveConstructibleOnly() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit MoveConstructibleOnly(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	MoveConstructibleOnly(const MoveConstructibleOnly&) = delete;
	MoveConstructibleOnly& operator=(const MoveConstructibleOnly&) = delete;

	MoveConstructibleOnly(MoveConstructibleOnly&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::MoveConstructed}
	{
		rhs.m_method = Method::MovedFrom;
	}

	MoveConstructibleOnly& operator=(MoveConstructibleOnly&&) = delete;

	int m_value;
	Method m_method;
};

class ThrowingMoveAssign
{
public:
	ThrowingMoveAssign() noexcept
		: m_value{42}
		, m_method{Method::DefaultConstructed}
	{
	}

	explicit ThrowingMoveAssign(int value) noexcept
		: m_value{value}
		, m_method{Method::ValueConstructed}
	{
	}

	ThrowingMoveAssign(const ThrowingMoveAssign&) = delete;
	ThrowingMoveAssign& operator=(const ThrowingMoveAssign&) = delete;

	ThrowingMoveAssign(ThrowingMoveAssign&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_method{Method::MoveConstructed}
	{
		rhs.m_method = Method::MovedFrom;
	}

	ThrowingMoveAssign& operator=(ThrowingMoveAssign&& rhs) noexcept(false)
	{
		m_value = rhs.m_value;
		m_method = Method::MoveAssigned;
		rhs.m_method = Method::MovedFrom;
		return *this;
	}

	int m_value;
	Method m_method;
};

int allocations = 0;
int deallocations = 0;
int copied = 0;
int moved = 0;

class TrackedElement
{
public:
	TrackedElement() noexcept
		: m_value{0}
	{
		++allocations;
	}

	explicit TrackedElement(int value) noexcept
		: m_value{value}
	{
		++allocations;
	}

	TrackedElement(const TrackedElement& rhs) noexcept
		: m_value{rhs.m_value}
	{
		++copied;
	}

	TrackedElement& operator=(const TrackedElement&) noexcept = default;

	TrackedElement(TrackedElement&& rhs) noexcept
		: m_value{rhs.m_value}
	{
		++moved;
	}

	TrackedElement& operator=(TrackedElement&&) noexcept = default;

	~TrackedElement() noexcept
	{
		++deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;
};

class TrackedElementNoDefault
{
public:
	explicit TrackedElementNoDefault(int value) noexcept
		: m_value{value}
	{
		++allocations;
	}

	TrackedElementNoDefault(const TrackedElementNoDefault& rhs) noexcept
		: m_value{rhs.m_value}
	{
		++copied;
	}

	TrackedElementNoDefault& operator=(const TrackedElementNoDefault&) noexcept = default;

	TrackedElementNoDefault(TrackedElementNoDefault&& rhs) noexcept
		: m_value{rhs.m_value}
	{
		++moved;
	}

	TrackedElementNoDefault& operator=(TrackedElementNoDefault&&) noexcept = default;

	~TrackedElementNoDefault() noexcept
	{
		++deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;
};

class NonCopyableTrackedElement
{
public:
	explicit NonCopyableTrackedElement(int value) noexcept
		: m_value{value}
	{
		++allocations;
	}

	NonCopyableTrackedElement(const NonCopyableTrackedElement&) = delete;
	NonCopyableTrackedElement& operator=(const NonCopyableTrackedElement&) = delete;
	NonCopyableTrackedElement(NonCopyableTrackedElement&&) noexcept = default;
	NonCopyableTrackedElement& operator=(NonCopyableTrackedElement&&) noexcept = default;

	~NonCopyableTrackedElement() noexcept
	{
		++deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;
};

template <typename T>
using TestQueue = QueueSpsc<T, 2>;

template <typename Q, typename T>
concept ConstPushable = requires(Q& queue, const T& value) { queue.try_push(value); };

template <typename Q, typename T>
concept RvaluePushable = requires(Q& queue, T&& value) { queue.try_push(std::move(value)); };

template <typename Q>
concept DefaultEmplaceable = requires(Q& queue) { queue.try_emplace(); };

template <typename Q>
concept IntEmplaceable = requires(Q& queue) { queue.try_emplace(42); };

template <typename Q>
concept MaybePopable = requires(Q& queue) { queue.pop(); };

template <typename Q, typename T>
concept OutputPopable = requires(Q& queue, T& value) { queue.try_pop(value); };

struct ThrowingDestructor
{
	~ThrowingDestructor() noexcept(false) {}
};

template <typename T>
concept ValidQueue = requires { typename QueueSpsc<T, 2>; };

}  // namespace

SCENARIO("QueueSpsc: type traits")
{
	using IntQueue = TestQueue<int>;
	static_assert(std::is_default_constructible_v<IntQueue>);
	static_assert(std::is_nothrow_default_constructible_v<IntQueue>);
	static_assert(std::is_nothrow_destructible_v<IntQueue>);
	static_assert(!std::is_copy_constructible_v<IntQueue>);
	static_assert(!std::is_copy_assignable_v<IntQueue>);
	static_assert(!std::is_move_constructible_v<IntQueue>);
	static_assert(!std::is_move_assignable_v<IntQueue>);

	static_assert(noexcept(std::declval<IntQueue&>().try_push(1)));
	static_assert(noexcept(std::declval<IntQueue&>().try_emplace(1)));
	static_assert(noexcept(std::declval<IntQueue&>().pop()));
	static_assert(noexcept(std::declval<IntQueue&>().try_pop(std::declval<int&>())));
	static_assert(noexcept(std::declval<IntQueue&>().clear()));

	static_assert(ValidQueue<int>);
	static_assert(!ValidQueue<ThrowingDestructor>);

	static_assert(ConstPushable<TestQueue<DefaultConstructible>, DefaultConstructible>);
	static_assert(RvaluePushable<TestQueue<DefaultConstructible>, DefaultConstructible>);
	static_assert(DefaultEmplaceable<TestQueue<DefaultConstructible>>);
	static_assert(IntEmplaceable<TestQueue<DefaultConstructible>>);
	static_assert(MaybePopable<TestQueue<DefaultConstructible>>);
	static_assert(OutputPopable<TestQueue<DefaultConstructible>, DefaultConstructible>);

	static_assert(ConstPushable<TestQueue<ExplicitConstructible>, ExplicitConstructible>);
	static_assert(RvaluePushable<TestQueue<ExplicitConstructible>, ExplicitConstructible>);
	static_assert(!DefaultEmplaceable<TestQueue<ExplicitConstructible>>);
	static_assert(IntEmplaceable<TestQueue<ExplicitConstructible>>);
	static_assert(MaybePopable<TestQueue<ExplicitConstructible>>);
	static_assert(OutputPopable<TestQueue<ExplicitConstructible>, ExplicitConstructible>);

	static_assert(ConstPushable<TestQueue<CopyableOnly>, CopyableOnly>);
	// Rvalues can still use the const-reference overload for copy-only types.
	static_assert(RvaluePushable<TestQueue<CopyableOnly>, CopyableOnly>);
	static_assert(DefaultEmplaceable<TestQueue<CopyableOnly>>);
	static_assert(IntEmplaceable<TestQueue<CopyableOnly>>);
	static_assert(!MaybePopable<TestQueue<CopyableOnly>>);
	static_assert(!OutputPopable<TestQueue<CopyableOnly>, CopyableOnly>);

	static_assert(!ConstPushable<TestQueue<MoveableOnly>, MoveableOnly>);
	static_assert(RvaluePushable<TestQueue<MoveableOnly>, MoveableOnly>);
	static_assert(DefaultEmplaceable<TestQueue<MoveableOnly>>);
	static_assert(IntEmplaceable<TestQueue<MoveableOnly>>);
	static_assert(MaybePopable<TestQueue<MoveableOnly>>);
	static_assert(OutputPopable<TestQueue<MoveableOnly>, MoveableOnly>);

	static_assert(!ConstPushable<TestQueue<NonCopyableNonMovable>, NonCopyableNonMovable>);
	static_assert(!RvaluePushable<TestQueue<NonCopyableNonMovable>, NonCopyableNonMovable>);
	static_assert(DefaultEmplaceable<TestQueue<NonCopyableNonMovable>>);
	static_assert(IntEmplaceable<TestQueue<NonCopyableNonMovable>>);
	static_assert(!MaybePopable<TestQueue<NonCopyableNonMovable>>);
	static_assert(!OutputPopable<TestQueue<NonCopyableNonMovable>, NonCopyableNonMovable>);

	static_assert(ConstPushable<TestQueue<CopyConstructibleOnly>, CopyConstructibleOnly>);
	static_assert(RvaluePushable<TestQueue<CopyConstructibleOnly>, CopyConstructibleOnly>);
	static_assert(DefaultEmplaceable<TestQueue<CopyConstructibleOnly>>);
	static_assert(IntEmplaceable<TestQueue<CopyConstructibleOnly>>);
	static_assert(!MaybePopable<TestQueue<CopyConstructibleOnly>>);
	static_assert(!OutputPopable<TestQueue<CopyConstructibleOnly>, CopyConstructibleOnly>);

	static_assert(!ConstPushable<TestQueue<MoveConstructibleOnly>, MoveConstructibleOnly>);
	static_assert(RvaluePushable<TestQueue<MoveConstructibleOnly>, MoveConstructibleOnly>);
	static_assert(DefaultEmplaceable<TestQueue<MoveConstructibleOnly>>);
	static_assert(IntEmplaceable<TestQueue<MoveConstructibleOnly>>);
	static_assert(MaybePopable<TestQueue<MoveConstructibleOnly>>);
	static_assert(!OutputPopable<TestQueue<MoveConstructibleOnly>, MoveConstructibleOnly>);

	static_assert(!ConstPushable<TestQueue<ThrowingMoveAssign>, ThrowingMoveAssign>);
	static_assert(RvaluePushable<TestQueue<ThrowingMoveAssign>, ThrowingMoveAssign>);
	static_assert(DefaultEmplaceable<TestQueue<ThrowingMoveAssign>>);
	static_assert(IntEmplaceable<TestQueue<ThrowingMoveAssign>>);
	static_assert(MaybePopable<TestQueue<ThrowingMoveAssign>>);
	static_assert(!OutputPopable<TestQueue<ThrowingMoveAssign>, ThrowingMoveAssign>);
}

SCENARIO("QueueSpsc: constructors")
{
	GIVEN("a default-constructed queue")
	{
		QueueSpsc<uint8_t, 6> dut{};

		WHEN("the queue is created")
		{
			THEN("it is empty")
			{
				REQUIRE(dut.empty());
			}
		}
	}
}

SCENARIO("QueueSpsc: observers")
{
	GIVEN("an empty queue")
	{
		QueueSpsc<uint8_t, 6> dut{};

		WHEN("inspecting the initial state")
		{
			THEN("capacity matches the fixed size")
			{
				REQUIRE(dut.capacity() == 6);
			}

			THEN("the queue is empty and not full")
			{
				REQUIRE(dut.empty());
				REQUIRE_FALSE(dut.full());
			}
		}
	}
}

SCENARIO("QueueSpsc: modifiers")
{
	GIVEN("an empty queue for empty pop")
	{
		QueueSpsc<uint8_t, 6> dut{};

		WHEN("popping an empty queue")
		{
			THEN("both pop forms fail")
			{
				uint8_t value = 0;
				REQUIRE_FALSE(dut.try_pop(value));
				REQUIRE_FALSE(dut.pop().has_value());
			}
		}
	}

	GIVEN("an empty queue for Maybe pop")
	{
		QueueSpsc<int, 3> dut{};

		WHEN("popping an empty queue")
		{
			THEN("an empty Maybe is returned")
			{
				REQUIRE_FALSE(dut.pop().has_value());
			}
		}

		WHEN("popping queued values")
		{
			REQUIRE(dut.try_push(1));
			REQUIRE(dut.try_push(2));

			THEN("values are returned in FIFO order")
			{
				auto first = dut.pop();
				REQUIRE(first.has_value());
				REQUIRE(first.value_or(0) == 1);

				auto second = dut.pop();
				REQUIRE(second.has_value());
				REQUIRE(second.value_or(0) == 2);

				REQUIRE_FALSE(dut.pop().has_value());
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("a queue containing a move-constructible-only element")
	{
		QueueSpsc<MoveConstructibleOnly, 2> dut{};
		REQUIRE(dut.try_emplace(42));

		WHEN("popping the element")
		{
			THEN("the Maybe contains the moved value")
			{
				const auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(result.match(
					[](const MoveConstructibleOnly& value) {
						return value.m_value == 42 && value.m_method == Method::MoveConstructed;
					},
					[](std::nullopt_t) { return false; }));
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("an empty queue for push and pop")
	{
		constexpr std::size_t capacity = 7;
		QueueSpsc<std::size_t, capacity> dut{};

		WHEN("pushing a single element")
		{
			REQUIRE(dut.try_push(1));

			THEN("the queue is not empty, nor full")
			{
				REQUIRE_FALSE(dut.empty());
				REQUIRE_FALSE(dut.full());
			}
		}

		WHEN("pushing data until full")
		{
			for (std::size_t i = 0; i < dut.capacity(); ++i) {
				REQUIRE(dut.try_push(i + 1));
				REQUIRE_FALSE(dut.empty());
			}

			THEN("no new data can be queued")
			{
				REQUIRE_FALSE(dut.try_push(0));
			}

			THEN("the queue is full and not empty")
			{
				REQUIRE(dut.full());
				REQUIRE_FALSE(dut.empty());
			}

			THEN("the queue contains the expected sequence")
			{
				std::size_t value = 0;
				for (std::size_t i = 0; i < dut.capacity(); ++i) {
					REQUIRE(dut.try_pop(value));
					REQUIRE(value == (i + 1));
				}
			}
		}
	}

	GIVEN("a full queue for push and pop")
	{
		constexpr std::size_t capacity = 6;
		QueueSpsc<std::size_t, capacity> dut{};
		for (std::size_t i = 0; i < dut.capacity(); ++i) {
			REQUIRE(dut.try_push(i + 1));
		}
		REQUIRE(dut.full());
		REQUIRE_FALSE(dut.empty());

		WHEN("pushing additional data")
		{
			THEN("push fails")
			{
				REQUIRE_FALSE(dut.try_push(99));
			}
		}

		WHEN("only after data is popped")
		{
			std::size_t value = 0;
			REQUIRE(dut.try_pop(value));
			REQUIRE(value == 1);
			REQUIRE_FALSE(dut.full());
			REQUIRE_FALSE(dut.empty());

			THEN("new data can be pushed to the queue")
			{
				REQUIRE(dut.try_push(dut.capacity()));
				REQUIRE(dut.full());
				REQUIRE_FALSE(dut.try_push(dut.capacity() + 1));
			}
		}

		WHEN("pop is called until empty")
		{
			REQUIRE_FALSE(dut.try_push(0));
			REQUIRE(dut.full());

			std::size_t value = 0;
			for (std::size_t i = 0; i < dut.capacity(); ++i) {
				REQUIRE_FALSE(dut.empty());
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == (i + 1));
				REQUIRE_FALSE(dut.full());
			}

			THEN("the queue is empty")
			{
				REQUIRE(dut.empty());
				REQUIRE_FALSE(dut.try_pop(value));
			}
		}
	}
	GIVEN("an empty queue for emplace")
	{
		constexpr std::size_t capacity = 3;
		QueueSpsc<std::size_t, capacity> dut{};

		WHEN("emplacing a single element")
		{
			REQUIRE(dut.try_emplace(1U));

			THEN("the queue is not empty, nor full")
			{
				REQUIRE_FALSE(dut.empty());
				REQUIRE_FALSE(dut.full());
			}
		}

		WHEN("emplacing data until full")
		{
			for (std::size_t i = 0; i < dut.capacity(); ++i) {
				REQUIRE(dut.try_emplace(i + 1U));
				REQUIRE_FALSE(dut.empty());
			}

			THEN("no new data can be queued")
			{
				REQUIRE_FALSE(dut.try_emplace(0U));
			}

			THEN("the queue is full and not empty")
			{
				REQUIRE(dut.full());
				REQUIRE_FALSE(dut.empty());
			}

			THEN("the queue contains the expected sequence")
			{
				std::size_t value = 0;
				for (std::size_t i = 0; i < dut.capacity(); ++i) {
					REQUIRE(dut.try_pop(value));
					REQUIRE(value == (i + 1));
				}
			}
		}
	}

	GIVEN("a full queue for emplace")
	{
		constexpr std::size_t capacity = 6;
		QueueSpsc<std::size_t, capacity> dut{};
		for (std::size_t i = 0; i < dut.capacity(); ++i) {
			REQUIRE(dut.try_push(i + 1));
		}
		REQUIRE(dut.full());
		REQUIRE_FALSE(dut.empty());

		WHEN("emplacing additional data")
		{
			THEN("emplace fails")
			{
				REQUIRE_FALSE(dut.try_emplace(99U));
			}
		}

		WHEN("only after data is popped")
		{
			std::size_t value = 0;
			REQUIRE(dut.try_pop(value));
			REQUIRE(value == 1);
			REQUIRE_FALSE(dut.full());
			REQUIRE_FALSE(dut.empty());

			THEN("new data can be emplaced into the queue")
			{
				REQUIRE(dut.try_emplace(dut.capacity()));
				REQUIRE(dut.full());
				REQUIRE_FALSE(dut.try_emplace(dut.capacity() + 1));
			}
		}
	}
	GIVEN("an empty queue with tracked elements")
	{
		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		constexpr std::size_t capacity = 6;
		QueueSpsc<TrackedElement, capacity> dut{};

		WHEN("pushing data to the queue")
		{
			REQUIRE(dut.try_push(TrackedElement{2}));
			REQUIRE(dut.try_push(TrackedElement{}));
			REQUIRE(dut.try_push(TrackedElement{4}));

			THEN("number of allocations match calls to push")
			{
				REQUIRE(allocations == 3);
				REQUIRE(deallocations == 3);
				REQUIRE(copied == 0);
				REQUIRE(moved == 3);
			}

			WHEN("calling clear")
			{
				dut.clear();
				REQUIRE(dut.empty());

				THEN("number of deallocations match the number of allocations")
				{
					REQUIRE(allocations == 3);
					REQUIRE(deallocations == (allocations + moved));
					REQUIRE(copied == 0);
					REQUIRE(moved == 3);
				}
			}
		}

		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		WHEN("creating objects in place")
		{
			REQUIRE(dut.try_emplace(6));

			THEN("number of allocations match calls to emplace")
			{
				REQUIRE(allocations == 1);
				REQUIRE(deallocations == 0);
				REQUIRE(copied == 0);
				REQUIRE(moved == 0);
			}

			WHEN("calling pop")
			{
				{
					auto value = TrackedElement{0};
					REQUIRE(dut.try_pop(value));
					REQUIRE(value.m_value == 6);
				}

				THEN("number of deallocations match the number of allocations")
				{
					REQUIRE(allocations == 2);
					REQUIRE(deallocations == 2);
					REQUIRE(copied == 0);
					REQUIRE(moved == 0);
				}
			}
		}
	}
	GIVEN("an empty queue with tracked elements without default constructors")
	{
		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		constexpr std::size_t capacity = 6;
		QueueSpsc<TrackedElementNoDefault, capacity> dut{};

		WHEN("pushing data to the queue")
		{
			REQUIRE(dut.try_push(TrackedElementNoDefault{2}));
			REQUIRE(dut.try_push(TrackedElementNoDefault{4}));

			THEN("number of allocations match calls to push")
			{
				REQUIRE(allocations == 2);
				REQUIRE(deallocations == 2);
				REQUIRE(copied == 0);
				REQUIRE(moved == 2);
			}

			WHEN("calling clear")
			{
				dut.clear();
				REQUIRE(dut.empty());

				THEN("number of deallocations match the number of allocations")
				{
					REQUIRE(allocations == 2);
					REQUIRE(deallocations == (allocations + moved));
					REQUIRE(copied == 0);
					REQUIRE(moved == 2);
				}
			}
		}

		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		WHEN("creating objects in place")
		{
			REQUIRE(dut.try_emplace(6));

			THEN("number of allocations match calls to emplace")
			{
				REQUIRE(allocations == 1);
				REQUIRE(deallocations == 0);
				REQUIRE(copied == 0);
				REQUIRE(moved == 0);
			}

			WHEN("calling pop")
			{
				{
					auto value = TrackedElementNoDefault{0};
					REQUIRE(dut.try_pop(value));
					REQUIRE(value.m_value == 6);
				}

				THEN("number of deallocations match the number of allocations")
				{
					REQUIRE(allocations == 2);
					REQUIRE(deallocations == 2);
					REQUIRE(copied == 0);
					REQUIRE(moved == 0);
				}
			}
		}
	}
	GIVEN("a full queue of trivial values")
	{
		QueueSpsc<int, 3> dut{};
		REQUIRE(dut.try_push(1));
		REQUIRE(dut.try_push(2));
		REQUIRE(dut.try_push(3));
		REQUIRE(dut.full());

		WHEN("clearing and reusing the queue")
		{
			dut.clear();

			THEN("the queue is empty and can be reused")
			{
				REQUIRE(dut.empty());
				REQUIRE_FALSE(dut.full());
				REQUIRE(dut.try_push(4));
				REQUIRE(dut.try_push(5));

				int value = 0;
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == 4);
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == 5);
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("a queue with tracked elements")
	{
		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		WHEN("clearing the queue")
		{
			{
				QueueSpsc<NonCopyableTrackedElement, 3> dut{};
				REQUIRE(dut.try_emplace(1));
				REQUIRE(dut.try_emplace(2));
				REQUIRE(dut.try_emplace(3));

				auto output = NonCopyableTrackedElement{0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 1);
				REQUIRE(dut.try_emplace(4));

				dut.clear();
				REQUIRE(dut.empty());
				REQUIRE(deallocations == 4);
			}

			THEN("all tracked objects are destroyed")
			{
				REQUIRE(allocations == deallocations);
			}
		}
	}
}

SCENARIO("QueueSpsc: lifetime")
{
	GIVEN("a queue with tracked elements")
	{
		allocations = 0;
		deallocations = 0;
		copied = 0;
		moved = 0;

		WHEN("destroying the queue")
		{
			{
				QueueSpsc<NonCopyableTrackedElement, 4> dut{};
				REQUIRE(dut.try_emplace(11));
				REQUIRE(dut.try_emplace(12));
				REQUIRE(dut.try_emplace(13));
				REQUIRE(allocations == 3);
				REQUIRE(deallocations == 0);
			}

			THEN("all tracked objects are destroyed")
			{
				REQUIRE(allocations == deallocations);
			}
		}
	}
}
