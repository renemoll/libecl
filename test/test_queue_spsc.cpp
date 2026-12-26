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

struct TrackingState
{
	int allocations = 0;
	int deallocations = 0;
	int copied = 0;
	int moved = 0;
};

class TrackedElement
{
public:
	explicit TrackedElement(TrackingState& state, int value = 0) noexcept
		: m_value{value}
		, m_state{&state}
	{
		++m_state->allocations;
	}

	TrackedElement(const TrackedElement& rhs) noexcept
		: m_value{rhs.m_value}
		, m_state{rhs.m_state}
	{
		++m_state->copied;
	}

	TrackedElement& operator=(const TrackedElement&) noexcept = default;

	TrackedElement(TrackedElement&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_state{rhs.m_state}
	{
		++m_state->moved;
	}

	TrackedElement& operator=(TrackedElement&&) noexcept = default;

	~TrackedElement() noexcept
	{
		++m_state->deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;

private:
	TrackingState* m_state;
};

class TrackedElementNoDefault
{
public:
	TrackedElementNoDefault(TrackingState& state, int value) noexcept
		: m_value{value}
		, m_state{&state}
	{
		++m_state->allocations;
	}

	TrackedElementNoDefault(const TrackedElementNoDefault& rhs) noexcept
		: m_value{rhs.m_value}
		, m_state{rhs.m_state}
	{
		++m_state->copied;
	}

	TrackedElementNoDefault& operator=(const TrackedElementNoDefault&) noexcept = default;

	TrackedElementNoDefault(TrackedElementNoDefault&& rhs) noexcept
		: m_value{rhs.m_value}
		, m_state{rhs.m_state}
	{
		++m_state->moved;
	}

	TrackedElementNoDefault& operator=(TrackedElementNoDefault&&) noexcept = default;

	~TrackedElementNoDefault() noexcept
	{
		++m_state->deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;

private:
	TrackingState* m_state;
};

class NonCopyableTrackedElement
{
public:
	NonCopyableTrackedElement(TrackingState& state, int value) noexcept
		: m_value{value}
		, m_state{&state}
	{
		++m_state->allocations;
	}

	NonCopyableTrackedElement(const NonCopyableTrackedElement&) = delete;
	NonCopyableTrackedElement& operator=(const NonCopyableTrackedElement&) = delete;
	NonCopyableTrackedElement(NonCopyableTrackedElement&&) noexcept = default;
	NonCopyableTrackedElement& operator=(NonCopyableTrackedElement&&) noexcept = default;

	~NonCopyableTrackedElement() noexcept
	{
		++m_state->deallocations;
	}

	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	int m_value;

private:
	TrackingState* m_state;
};

class MoveCountedElement
{
public:
	explicit MoveCountedElement(TrackingState& state) noexcept
		: m_state{&state}
	{
		++m_state->allocations;
	}

	MoveCountedElement(const MoveCountedElement&) = delete;

	MoveCountedElement(MoveCountedElement&& rhs) noexcept
		: m_state{rhs.m_state}
	{
		++m_state->moved;
	}

	~MoveCountedElement() noexcept
	{
		++m_state->deallocations;
	}

private:
	TrackingState* m_state;
};

class CopyCountedElement
{
public:
	explicit CopyCountedElement(TrackingState& state) noexcept
		: m_state{&state}
	{
		++m_state->allocations;
	}

	CopyCountedElement(const CopyCountedElement& rhs) noexcept
		: m_state{rhs.m_state}
	{
		++m_state->copied;
	}

	CopyCountedElement(CopyCountedElement&&) = delete;

	~CopyCountedElement() noexcept
	{
		++m_state->deallocations;
	}

private:
	TrackingState* m_state;
};

class ImplicitCopyCountedElement
{
public:
	explicit ImplicitCopyCountedElement(TrackingState& state) noexcept
		: m_state{&state}
	{
		++m_state->allocations;
	}

	ImplicitCopyCountedElement(const ImplicitCopyCountedElement& rhs) noexcept
		: m_state{rhs.m_state}
	{
		++m_state->copied;
	}

	~ImplicitCopyCountedElement() noexcept
	{
		++m_state->deallocations;
	}

private:
	TrackingState* m_state;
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

struct NothrowIntConsumer
{
	void operator()(int&) noexcept {}
};

struct ThrowingIntConsumer
{
	void operator()(int&) noexcept(false) {}
};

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
	static_assert(noexcept(std::declval<IntQueue&>().try_consume(std::declval<NothrowIntConsumer>())));
	static_assert(!noexcept(std::declval<IntQueue&>().try_consume(std::declval<ThrowingIntConsumer>())));
	static_assert(noexcept(std::declval<TestQueue<CopyableOnly>&>().try_push(std::declval<CopyableOnly&&>())));
	static_assert(noexcept(std::declval<TestQueue<CopyableOnly>&>().pop()));
	static_assert(noexcept(std::declval<TestQueue<CopyableOnly>&>().try_pop(std::declval<CopyableOnly&>())));
	static_assert(noexcept(std::declval<TestQueue<CopyConstructibleOnly>&>().pop()));
	static_assert(noexcept(std::declval<IntQueue&>().clear()));

	static_assert(ValidQueue<int>);
	static_assert(!ValidQueue<ThrowingDestructor>);

	static_assert(!std::is_copy_constructible_v<MoveCountedElement>);
	static_assert(std::is_nothrow_move_constructible_v<MoveCountedElement>);
	static_assert(!std::is_nothrow_move_constructible_v<CopyCountedElement>);
	static_assert(std::is_nothrow_copy_constructible_v<CopyCountedElement>);
	static_assert(std::is_nothrow_move_constructible_v<ImplicitCopyCountedElement>);
	static_assert(std::is_nothrow_copy_constructible_v<ImplicitCopyCountedElement>);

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
	// Rvalues use copy construction when move construction is unavailable.
	static_assert(RvaluePushable<TestQueue<CopyableOnly>, CopyableOnly>);
	static_assert(DefaultEmplaceable<TestQueue<CopyableOnly>>);
	static_assert(IntEmplaceable<TestQueue<CopyableOnly>>);
	static_assert(MaybePopable<TestQueue<CopyableOnly>>);
	static_assert(OutputPopable<TestQueue<CopyableOnly>, CopyableOnly>);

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
	static_assert(MaybePopable<TestQueue<CopyConstructibleOnly>>);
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
			THEN("the initial state is valid")
			{
				REQUIRE(dut.capacity() == 6);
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
				uint8_t value = 42;
				REQUIRE_FALSE(dut.try_pop(value));
				REQUIRE(value == 42);
				REQUIRE_FALSE(dut.pop().has_value());
			}
		}
	}

	GIVEN("an empty queue for callback consumption")
	{
		QueueSpsc<int, 2> dut{};

		WHEN("consuming an empty queue")
		{
			bool called = false;

			THEN("the callback is not invoked")
			{
				REQUIRE_FALSE(dut.try_consume([&](int&) { called = true; }));
				REQUIRE_FALSE(called);
			}
		}

		WHEN("consuming the front element")
		{
			REQUIRE(dut.try_push(1));
			REQUIRE(dut.try_push(2));

			THEN("the callback receives the front and the queue advances")
			{
				int initial = 0;
				int updated = 0;
				REQUIRE(dut.try_consume([&](int& value) {
					initial = value;
					value = 10;
					updated = value;
				}));
				REQUIRE(initial == 1);
				REQUIRE(updated == 10);

				int value = 0;
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == 2);
				REQUIRE(dut.empty());
			}
		}

		WHEN("the callback throws")
		{
			REQUIRE(dut.try_push(42));

			THEN("the element remains queued")
			{
				REQUIRE_THROWS(dut.try_consume([](int&) { throw 42; }));

				int value = 0;
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == 42);
			}
		}
	}

	GIVEN("a queue for wrapped consumption")
	{
		QueueSpsc<int, 2> dut{};

		WHEN("consuming and reusing the queue across a wrap")
		{
			REQUIRE(dut.try_push(1));
			REQUIRE(dut.try_push(2));
			REQUIRE(dut.full());

			auto first = dut.pop();
			REQUIRE(first.has_value());
			REQUIRE(first.value_or(0) == 1);

			REQUIRE(dut.try_push(3));
			REQUIRE(dut.full());

			int consumed = 0;
			REQUIRE(dut.try_consume([&](const int& value) { consumed = value; }));
			REQUIRE(consumed == 2);

			REQUIRE(dut.try_push(4));
			REQUIRE(dut.full());

			auto second = dut.pop();
			REQUIRE(second.has_value());
			REQUIRE(second.value_or(0) == 3);

			REQUIRE(dut.try_consume([&](const int& value) { consumed = value; }));
			REQUIRE(consumed == 4);
			REQUIRE(dut.empty());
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
	GIVEN("an empty queue with a copy-only element")
	{
		QueueSpsc<CopyableOnly, 2> dut{};

		WHEN("pushing an rvalue")
		{
			CopyableOnly source{42};
			REQUIRE(dut.try_push(std::move(source)));

			THEN("the source is copied")
			{
				REQUIRE(source.m_method == Method::ValueConstructed);

				bool copied = false;
				REQUIRE(dut.try_consume([&](const CopyableOnly& value) {
					copied = value.m_value == 42 && value.m_method == Method::CopyConstructed;
				}));
				REQUIRE(copied);
				REQUIRE(dut.empty());
			}
		}

		WHEN("popping the element")
		{
			REQUIRE(dut.try_emplace(42));

			THEN("pop copy-constructs the result")
			{
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(result.match(
					[](const CopyableOnly& value) {
						return value.m_value == 42 && value.m_method == Method::CopyConstructed;
					},
					[](std::nullopt_t) { return false; }));
				REQUIRE(dut.empty());
			}
		}

		WHEN("popping into an output object")
		{
			REQUIRE(dut.try_emplace(42));

			THEN("try_pop copy-assigns the result")
			{
				CopyableOnly output{0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 42);
				REQUIRE(output.m_method == Method::CopyAssigned);
				REQUIRE(dut.empty());
			}
		}
	}

	GIVEN("an empty queue with a copy-constructible-only element")
	{
		QueueSpsc<CopyConstructibleOnly, 2> dut{};

		WHEN("popping the element")
		{
			REQUIRE(dut.try_emplace(42));

			THEN("pop copy-constructs without assignment or move")
			{
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(result.match(
					[](const CopyConstructibleOnly& value) {
						return value.m_value == 42 && value.m_method == Method::CopyConstructed;
					},
					[](std::nullopt_t) { return false; }));
				REQUIRE(dut.empty());
			}
		}
	}

	GIVEN("an empty queue with a move-assignable element")
	{
		QueueSpsc<DefaultConstructible, 2> dut{};
		REQUIRE(dut.try_emplace(42));

		WHEN("popping into an output object")
		{
			THEN("try_pop prefers move assignment")
			{
				DefaultConstructible output{0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 42);
				REQUIRE(output.m_method == Method::MoveAssigned);
				REQUIRE(dut.empty());
			}
		}
	}

	GIVEN("an empty queue with a default-constructible element")
	{
		QueueSpsc<DefaultConstructible, 2> dut{};

		WHEN("default constructing in place")
		{
			REQUIRE(dut.try_emplace());

			THEN("the default value is stored")
			{
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(result.match(
					[](const DefaultConstructible& value) {
						// pop() move-constructs the returned object.
						return value.m_value == 42 && value.m_method == Method::MoveConstructed;
					},
					[](std::nullopt_t) { return false; }));
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("an empty queue with a non-movable default-constructible element")
	{
		QueueSpsc<NonCopyableNonMovable, 2> dut{};

		WHEN("default constructing in place")
		{
			REQUIRE(dut.try_emplace());

			THEN("the element can be cleared without copy or move")
			{
				REQUIRE_FALSE(dut.empty());
				dut.clear();
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("a queue with a non-movable element for callback consumption")
	{
		QueueSpsc<NonCopyableNonMovable, 2> dut{};
		REQUIRE(dut.try_emplace(42));

		WHEN("consuming the element in place")
		{
			THEN("the callback can inspect it without copy or move")
			{
				bool consumed = false;
				REQUIRE(dut.try_consume([&](NonCopyableNonMovable& value) noexcept {
					consumed = value.m_value == 42 && value.m_method == Method::ValueConstructed;
				}));
				REQUIRE(consumed);
				REQUIRE(dut.empty());
			}
		}
	}

	GIVEN("an empty queue for move-only push")
	{
		QueueSpsc<MoveConstructibleOnly, 2> dut{};

		WHEN("pushing a move-only rvalue")
		{
			MoveConstructibleOnly source{42};
			REQUIRE(dut.try_push(std::move(source)));

			THEN("the source is moved from and the value is preserved")
			{
				REQUIRE(source.m_method == Method::MovedFrom);

				auto result = dut.pop();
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

			THEN("the full queue rejects pushes and preserves FIFO order")
			{
				CHECK(dut.full());
				CHECK_FALSE(dut.empty());
				CHECK_FALSE(dut.try_push(0));

				std::size_t value = 0;
				for (std::size_t i = 0; i < dut.capacity(); ++i) {
					REQUIRE(dut.try_pop(value));
					CHECK(value == (i + 1));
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

			THEN("the full queue rejects emplaces and preserves FIFO order")
			{
				CHECK(dut.full());
				CHECK_FALSE(dut.empty());
				CHECK_FALSE(dut.try_emplace(0U));

				std::size_t value = 0;
				for (std::size_t i = 0; i < dut.capacity(); ++i) {
					REQUIRE(dut.try_pop(value));
					CHECK(value == (i + 1));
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
		TrackingState state{};

		constexpr std::size_t capacity = 6;
		QueueSpsc<TrackedElement, capacity> dut{};

		WHEN("pushing data to the queue")
		{
			REQUIRE(dut.try_push(TrackedElement{state, 2}));
			REQUIRE(dut.try_push(TrackedElement{state}));
			REQUIRE(dut.try_push(TrackedElement{state, 4}));

			THEN("push and clear update lifetime counts")
			{
				REQUIRE(state.allocations == 3);
				REQUIRE(state.deallocations == 3);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 3);

				dut.clear();
				REQUIRE(dut.empty());

				REQUIRE(state.allocations == 3);
				REQUIRE(state.deallocations == (state.allocations + state.moved));
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 3);
			}
		}

		WHEN("pushing an lvalue")
		{
			TrackedElement source{state, 8};
			REQUIRE(dut.try_push(source));

			THEN("the element is copied")
			{
				REQUIRE(source.m_value == 8);
				REQUIRE(state.copied == 1);
				REQUIRE(state.moved == 0);

				auto output = TrackedElement{state, 0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 8);
				REQUIRE(state.allocations == 2);
				REQUIRE(state.deallocations == 1);
			}
		}

		WHEN("creating objects in place")
		{
			REQUIRE(dut.try_emplace(state, 6));

			THEN("emplace and pop update lifetime counts")
			{
				REQUIRE(state.allocations == 1);
				REQUIRE(state.deallocations == 0);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);

				{
					auto value = TrackedElement{state, 0};
					REQUIRE(dut.try_pop(value));
					REQUIRE(value.m_value == 6);
				}

				REQUIRE(state.allocations == 2);
				REQUIRE(state.deallocations == 2);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);
			}
		}

		WHEN("consuming an element with a callback")
		{
			REQUIRE(dut.try_emplace(state, 6));

			THEN("the consumed element is destroyed")
			{
				bool consumed = false;
				REQUIRE(dut.try_consume([&](const TrackedElement& value) { consumed = value.m_value == 6; }));
				REQUIRE(consumed);
				REQUIRE(state.allocations == 1);
				REQUIRE(state.deallocations == 1);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);
				REQUIRE(dut.empty());
			}
		}

		WHEN("the callback throws")
		{
			REQUIRE(dut.try_emplace(state, 6));

			THEN("the element remains queued and can be consumed later")
			{
				REQUIRE_THROWS(dut.try_consume([](const TrackedElement&) { throw 42; }));

				REQUIRE(state.allocations == 1);
				REQUIRE(state.deallocations == 0);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);
				REQUIRE_FALSE(dut.empty());

				bool consumed = false;
				REQUIRE(dut.try_consume([&](const TrackedElement& value) { consumed = value.m_value == 6; }));
				REQUIRE(consumed);
				REQUIRE(state.deallocations == 1);
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("a full queue with tracked elements")
	{
		TrackingState state{};
		QueueSpsc<TrackedElement, 2> dut{};
		REQUIRE(dut.try_emplace(state, 1));
		REQUIRE(dut.try_emplace(state, 2));
		REQUIRE(dut.full());

		WHEN("pushing and emplacing while full")
		{
			TrackedElement lvalue_source{state, 3};
			TrackedElement rvalue_source{state, 4};
			const auto allocations = state.allocations;

			REQUIRE_FALSE(dut.try_push(lvalue_source));
			REQUIRE_FALSE(dut.try_push(std::move(rvalue_source)));
			REQUIRE_FALSE(dut.try_emplace(state, 5));

			THEN("no new elements are constructed and FIFO is preserved")
			{
				REQUIRE(state.allocations == allocations);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);
				REQUIRE(lvalue_source.m_value == 3);
				REQUIRE(rvalue_source.m_value == 4);

				TrackedElement output{state, 0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 1);
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 2);
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("an empty queue with tracked elements without default constructors")
	{
		TrackingState state{};

		constexpr std::size_t capacity = 6;
		QueueSpsc<TrackedElementNoDefault, capacity> dut{};

		WHEN("pushing data to the queue")
		{
			REQUIRE(dut.try_push(TrackedElementNoDefault{state, 2}));
			REQUIRE(dut.try_push(TrackedElementNoDefault{state, 4}));

			THEN("push and clear update lifetime counts")
			{
				REQUIRE(state.allocations == 2);
				REQUIRE(state.deallocations == 2);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 2);

				dut.clear();
				REQUIRE(dut.empty());

				REQUIRE(state.allocations == 2);
				REQUIRE(state.deallocations == (state.allocations + state.moved));
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 2);
			}
		}

		WHEN("creating objects in place")
		{
			REQUIRE(dut.try_emplace(state, 6));

			THEN("emplace and pop update lifetime counts")
			{
				REQUIRE(state.allocations == 1);
				REQUIRE(state.deallocations == 0);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);

				{
					auto value = TrackedElementNoDefault{state, 0};
					REQUIRE(dut.try_pop(value));
					REQUIRE(value.m_value == 6);
				}

				REQUIRE(state.allocations == 2);
				REQUIRE(state.deallocations == 2);
				REQUIRE(state.copied == 0);
				REQUIRE(state.moved == 0);
			}
		}
	}
	GIVEN("a queue with capacity one")
	{
		QueueSpsc<int, 1> dut{};

		WHEN("using the single slot repeatedly")
		{
			REQUIRE(dut.try_push(1));
			REQUIRE(dut.full());
			REQUIRE_FALSE(dut.try_push(2));

			int value = 0;
			REQUIRE(dut.try_pop(value));
			REQUIRE(value == 1);
			REQUIRE(dut.empty());

			REQUIRE(dut.try_push(3));

			THEN("the queue remains reusable")
			{
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(result.value_or(0) == 3);
				REQUIRE(dut.empty());
			}
		}
	}
	GIVEN("an empty queue for clear")
	{
		QueueSpsc<int, 2> dut{};

		WHEN("clearing and reusing it")
		{
			dut.clear();

			THEN("the queue remains reusable")
			{
				REQUIRE(dut.empty());
				REQUIRE(dut.try_push(1));

				int value = 0;
				REQUIRE(dut.try_pop(value));
				REQUIRE(value == 1);
				REQUIRE(dut.empty());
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
		TrackingState state{};

		WHEN("clearing the queue")
		{
			{
				QueueSpsc<NonCopyableTrackedElement, 3> dut{};
				REQUIRE(dut.try_emplace(state, 1));
				REQUIRE(dut.try_emplace(state, 2));
				REQUIRE(dut.try_emplace(state, 3));

				auto output = NonCopyableTrackedElement{state, 0};
				REQUIRE(dut.try_pop(output));
				REQUIRE(output.m_value == 1);
				REQUIRE(dut.try_emplace(state, 4));

				dut.clear();
				REQUIRE(dut.empty());
				REQUIRE(state.deallocations == 4);

				REQUIRE(dut.try_emplace(state, 5));
				auto reused = NonCopyableTrackedElement{state, 0};
				REQUIRE(dut.try_pop(reused));
				REQUIRE(reused.m_value == 5);
				REQUIRE(dut.empty());
			}

			THEN("all tracked objects are destroyed")
			{
				REQUIRE(state.allocations == state.deallocations);
			}
		}
	}
}

SCENARIO("QueueSpsc: lifetime")
{
	GIVEN("a queue with tracked elements")
	{
		TrackingState state{};

		WHEN("destroying the queue")
		{
			{
				QueueSpsc<NonCopyableTrackedElement, 4> dut{};
				REQUIRE(dut.try_emplace(state, 11));
				REQUIRE(dut.try_emplace(state, 12));
				REQUIRE(dut.try_emplace(state, 13));
				REQUIRE(state.allocations == 3);
				REQUIRE(state.deallocations == 0);
			}

			THEN("all tracked objects are destroyed")
			{
				REQUIRE(state.allocations == state.deallocations);
			}
		}
	}

	GIVEN("a move-only element for pop")
	{
		TrackingState state{};

		WHEN("popping the element")
		{
			{
				QueueSpsc<MoveCountedElement, 2> dut{};
				REQUIRE(dut.try_emplace(state));
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(state.moved == 1);
				REQUIRE(state.copied == 0);
				REQUIRE(state.deallocations == 1);
				REQUIRE(dut.empty());
			}

			THEN("the queued and returned elements are destroyed")
			{
				REQUIRE(state.deallocations == 2);
			}
		}
	}

	GIVEN("an explicitly copy-only element for pop")
	{
		TrackingState state{};

		WHEN("popping the element")
		{
			{
				QueueSpsc<CopyCountedElement, 2> dut{};
				REQUIRE(dut.try_emplace(state));
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(state.copied == 1);
				REQUIRE(state.moved == 0);
				REQUIRE(state.deallocations == 1);
				REQUIRE(dut.empty());
			}

			THEN("the queued and returned elements are destroyed")
			{
				REQUIRE(state.deallocations == 2);
			}
		}
	}

	GIVEN("an implicitly copy-only element for pop")
	{
		TrackingState state{};

		WHEN("popping the element")
		{
			{
				QueueSpsc<ImplicitCopyCountedElement, 2> dut{};
				REQUIRE(dut.try_emplace(state));
				auto result = dut.pop();
				REQUIRE(result.has_value());
				REQUIRE(state.copied == 1);
				REQUIRE(state.moved == 0);
				REQUIRE(state.deallocations == 1);
				REQUIRE(dut.empty());
			}

			THEN("the queued and returned elements are destroyed")
			{
				REQUIRE(state.deallocations == 2);
			}
		}
	}
}
