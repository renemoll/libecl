/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2025 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#ifndef LIBECL_CONTAINERS_QUEUE_SPSC_H
#define LIBECL_CONTAINERS_QUEUE_SPSC_H

#include "libecl/bob_config_options.hpp"
#include "libecl/containers/aligned_storage.hpp"
#include "libecl/types/maybe.hpp"

#include <array>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <functional>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>

namespace libecl::containers {
/*!
 * \brief    Simple SPSC FIFO queue
 * \tparam T The type to store.
 * \tparam N Queue capacity.
 * \todo     Verify move only types
 *
 * Single Producer, Single Consumer queue with:
 * - Fixed capacity.
 * - Lock-free, wait-free for trivial types.
 * - Does not overwrite existing data when full.
 */
template <typename T, std::size_t N>
	requires(std::is_nothrow_destructible_v<T>)
class QueueSpsc
{
	static_assert(N > 0, "Queue capacity must be greater than 0.");
	static_assert(N < std::numeric_limits<std::size_t>::max(), "Queue capacity is too large.");

public:
	using value_type = T;
	using size_type = std::size_t;
	using pointer = std::add_pointer_t<T>;
	using const_pointer = std::add_pointer_t<std::add_const_t<value_type>>;
	using reference = std::add_lvalue_reference_t<value_type>;
	using const_reference = std::add_lvalue_reference_t<std::add_const_t<value_type>>;
	using r_reference = std::add_rvalue_reference_t<value_type>;

	QueueSpsc() noexcept = default;
	QueueSpsc(QueueSpsc const&) = delete;
	QueueSpsc& operator=(QueueSpsc const&) = delete;
	QueueSpsc(QueueSpsc&&) = delete;
	QueueSpsc& operator=(QueueSpsc&&) = delete;

	~QueueSpsc() noexcept
	{
		clear();
	}

	//! \returns The maximum number of elements the queue can store.
	[[nodiscard]] static constexpr size_type capacity() noexcept
	{
		return N;
	}

	//! \returns True when the queue is empty, false otherwise.
	[[nodiscard]] bool empty() const noexcept
	{
		const auto read_index = m_read.load(std::memory_order_relaxed);
		const auto write_index = m_write.load(std::memory_order_acquire);
		return read_index == write_index;
	}

	//! \returns True when the queue is full, false otherwise.
	[[nodiscard]] bool full() const noexcept
	{
		const auto read_index = m_read.load(std::memory_order_acquire);
		const auto write_index = m_write.load(std::memory_order_relaxed);
		return next_index(write_index) == read_index;
	}

	/*!
	 * \brief   Tries to push the given \a value into an empty slot within the queue.
	 * \param   value The value to store.
	 * \returns True when \a value is accepted, false if the queue is full.
	 */
	[[nodiscard]] bool try_push(const_reference value) noexcept
		requires(std::is_nothrow_copy_constructible_v<value_type>)
	{
		const size_type write_index = m_write.load(std::memory_order_relaxed);
		const size_type next_write = next_index(write_index);

		if (next_write == m_read_cache) [[unlikely]] {
			m_read_cache = m_read.load(std::memory_order_acquire);
			if (next_write == m_read_cache) [[unlikely]] {
				return false;
			}
		}

		m_storage[write_index].store(value);
		m_write.store(next_write, std::memory_order_release);
		return true;
	}

	/*!
	 * \brief   Tries to push the given \a value into an empty slot within the queue.
	 * \param   value The value to move or copy into the queue.
	 * \returns True when \a value is accepted, false if the queue is full.
	 */
	[[nodiscard]] bool try_push(r_reference value) noexcept
		requires(std::is_nothrow_move_constructible_v<value_type> || std::is_nothrow_copy_constructible_v<value_type>)
	{
		const size_type write_index = m_write.load(std::memory_order_relaxed);
		const size_type next_write = next_index(write_index);

		if (next_write == m_read_cache) [[unlikely]] {
			m_read_cache = m_read.load(std::memory_order_acquire);
			if (next_write == m_read_cache) [[unlikely]] {
				return false;
			}
		}

		if constexpr (std::is_nothrow_move_constructible_v<value_type>) {
			m_storage[write_index].store(std::move(value));
		} else {
			m_storage[write_index].store(static_cast<const_reference>(value));
		}
		m_write.store(next_write, std::memory_order_release);
		return true;
	}

	/*!
	 * \brief   Tries to construct a new object, in-place, in an empty slot within the queue.
	 * \param   args The arguments to the new object.
	 * \returns True when the object was constructed, false if the queue is full.
	 */
	template <typename... Args>
		requires(std::is_nothrow_constructible_v<T, Args...>)
	[[nodiscard]] bool try_emplace(Args&&... args) noexcept
	{
		const size_type write_index = m_write.load(std::memory_order_relaxed);
		const size_type next_write = next_index(write_index);

		if (next_write == m_read_cache) [[unlikely]] {
			m_read_cache = m_read.load(std::memory_order_acquire);
			if (next_write == m_read_cache) [[unlikely]] {
				return false;
			}
		}

		m_storage[write_index].emplace(std::forward<Args>(args)...);
		m_write.store(next_write, std::memory_order_release);
		return true;
	}

	/*!
	 * \brief   Removes and returns the first element, or an empty Maybe if the queue is empty.
	 * \returns A Maybe containing the removed element, or an empty Maybe.
	 * \note    The element is moved when possible, otherwise it is copied.
	 */
	[[nodiscard]] Maybe<value_type> pop() noexcept
		requires(std::is_nothrow_move_constructible_v<value_type> || std::is_nothrow_copy_constructible_v<value_type>)
	{
		size_type read_index = 0;
		if (!try_pop_index(read_index)) {
			return {};
		}

		// Publish the consumed element after the returned Maybe is constructed.
		PopGuard guard{*this, read_index};
		if constexpr (std::is_nothrow_move_constructible_v<value_type>) {
			return Maybe<value_type>{std::in_place, std::move(*m_storage[read_index].data())};
		} else {
			return Maybe<value_type>{std::in_place, static_cast<const_reference>(*m_storage[read_index].data())};
		}
	}

	/*!
	 * \brief   Tries to remove the first element and move or copy it into \a value.
	 * \param   value The destination for the removed element.
	 * \returns True when an element is removed, false if the queue is empty.
	 * \note    The element is move-assigned when possible, otherwise it is copy-assigned.
	 */
	[[nodiscard]] bool try_pop(value_type& value) noexcept
		requires(std::is_nothrow_move_assignable_v<value_type> || std::is_nothrow_copy_assignable_v<value_type>)
	{
		size_type read_index = 0;
		if (!try_pop_index(read_index)) {
			return false;
		}

		if constexpr (std::is_nothrow_move_assignable_v<value_type>) {
			value = std::move(*m_storage[read_index].data());
		} else {
			value = static_cast<const_reference>(*m_storage[read_index].data());
		}
		destroy_and_advance(read_index);
		return true;
	}

	/*!
	 * \brief   Tries to consume the first element by invoking \a callback with it.
	 * \param   callback Callable invoked with a mutable reference to the first element.
	 * \returns True when an element was consumed, false if the queue is empty.
	 * \pre     The callback must not retain a reference or pointer to the element
	 *          beyond the call, and must not access the queue recursively.
	 * \note    If the callback throws, the element remains queued but may have been
	 *          modified. The callback may block.
	 */
	template <typename F>
		requires(std::is_invocable_v<F, value_type&>)
	[[nodiscard]] bool try_consume(F&& callback) noexcept(std::is_nothrow_invocable_v<F, value_type&>)
	{
		size_type read_index = 0;
		if (!try_pop_index(read_index)) {
			return false;
		}

		std::invoke(std::forward<F>(callback), *m_storage[read_index].data());
		destroy_and_advance(read_index);
		return true;
	}

	/*!
	 * \brief Resets the queue, any stored objects are destroyed.
	 * \note  This operation is not thread-safe and should only be called when no other thread is accessing the queue.
	 */
	void clear() noexcept
	{
		size_type read_index = m_read;
		size_type write_index = m_write;
		while (read_index != write_index) {
			m_storage[read_index].destroy();
			read_index = next_index(read_index);
		}

		m_read = 0;
		m_write = 0;
		m_read_cache = 0;
		m_write_cache = 0;
	}

private:
	// Note: m_storage has size `N + 1` to allow differentiation between full and empty.
	std::array<AlignedStorage<value_type>, N + 1> m_storage;

#if defined(__cpp_lib_hardware_interference_size) && (__cpp_lib_hardware_interference_size >= 201603L)
#pragma GCC diagnostic push
#if BOB_COMPILER_GCC
#pragma GCC diagnostic ignored "-Winterference-size"
#endif

	constexpr static std::size_t padding_size = std::hardware_destructive_interference_size;

#pragma GCC diagnostic pop
#else
	constexpr static std::size_t padding_size = 64;
#endif

	static_assert(std::atomic<size_type>::is_always_lock_free);

	alignas(padding_size) std::atomic<size_type> m_write{0};
	alignas(padding_size) std::atomic<size_type> m_read{0};
	alignas(padding_size) size_type m_write_cache{0};
	alignas(padding_size) size_type m_read_cache{0};

	void destroy_and_advance(size_type read_index) noexcept
	{
		m_storage[read_index].destroy();
		m_read.store(next_index(read_index), std::memory_order_release);
	}

	// Avoids a second copy or move by delaying cleanup until the returned Maybe is constructed.
	class PopGuard
	{
	public:
		PopGuard(QueueSpsc& queue, size_type read_index) noexcept
			: m_queue{&queue}
			, m_read_index{read_index}
		{
		}

		PopGuard(const PopGuard&) = delete;
		PopGuard& operator=(const PopGuard&) = delete;
		PopGuard(PopGuard&&) = delete;
		PopGuard& operator=(PopGuard&&) = delete;

		~PopGuard() noexcept
		{
			m_queue->destroy_and_advance(m_read_index);
		}

	private:
		QueueSpsc* m_queue;
		size_type m_read_index;
	};

	[[nodiscard]] bool try_pop_index(size_type& read_index) noexcept
	{
		read_index = m_read.load(std::memory_order_relaxed);
		if (read_index == m_write_cache) [[unlikely]] {
			m_write_cache = m_write.load(std::memory_order_acquire);
			if (read_index == m_write_cache) [[unlikely]] {
				return false;
			}
		}
		return true;
	}

	[[nodiscard]] std::size_t next_index(std::size_t index) const noexcept
	{
		const auto next = index + 1;
		if (next == m_storage.size()) [[unlikely]] {
			return 0;
		}
		return next;
	}
};
}  // namespace libecl::containers

#endif
