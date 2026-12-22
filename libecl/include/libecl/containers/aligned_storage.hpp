/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2025 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#ifndef LIBECL_CONTAINERS_ALIGNED_STORAGE_H
#define LIBECL_CONTAINERS_ALIGNED_STORAGE_H

#include <cassert>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace libecl::containers {

/*!
 * \class     AlignedStorage
 * \brief     Aligned memory to store an arbitrary object.
 * \ttparam T Type of the object to store.
 */
// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init,hicpp-member-init)
// Intentionally leaving m_storage uninitialized, as objects are constructed
// in it via placement new (`store`/`emplace`), so zero-initialization would
// only waste work.
template <typename T>
	requires(std::is_nothrow_destructible_v<T>)
class AlignedStorage
{  // NOLINTEND(cppcoreguidelines-pro-type-member-init,hicpp-member-init)
public:
	using value_type = T;
	using pointer = std::add_pointer_t<T>;
	using const_pointer = std::add_pointer_t<const T>;
	using reference = std::add_lvalue_reference_t<value_type>;
	using const_reference = std::add_lvalue_reference_t<std::add_const_t<value_type>>;
	using rvalue_reference = std::add_rvalue_reference_t<value_type>;

	AlignedStorage() noexcept = default;
	~AlignedStorage() noexcept
	{
		destroy();
	}

	AlignedStorage(const AlignedStorage&) = delete;
	AlignedStorage& operator=(const AlignedStorage&) = delete;

	AlignedStorage(AlignedStorage&&) = delete;
	AlignedStorage& operator=(AlignedStorage&&) = delete;

	/*!
	 * \brief Store a copy of \a value in the buffer.
	 * \pre   The buffer is empty, no object is stored in there.
	 * \post  The object is stored in the buffer.
	 */
	void store(const_reference value) noexcept
		requires(std::is_nothrow_copy_constructible_v<T>)
	{
		assert(m_data == nullptr);
		m_data = ::new (&m_storage) value_type(value);
	}

	/*!
	 * \brief Move \a value in the buffer.
	 * \pre   The buffer is empty, no object is stored in there.
	 * \post  The object is stored in the buffer.
	 */
	void store(rvalue_reference value) noexcept
		requires(std::is_nothrow_move_constructible_v<T>)
	{
		assert(m_data == nullptr);
		m_data = ::new (&m_storage) value_type(std::move(value));
	}

	/*!
	 * \brief Construct a new object in the buffer.
	 * \pre   The buffer is empty, no object is stored in there.
	 * \post  The object is stored in the buffer.
	 */
	template <typename... Args>
		requires(std::is_nothrow_constructible_v<T, Args...>)
	void emplace(Args&&... args) noexcept
	{
		assert(m_data == nullptr);
		m_data = ::new (&m_storage) value_type(std::forward<Args>(args)...);
	}

	/*!
	 * \brief Destroy the object current stored.
	 * \post  The buffer is empty.
	 */
	void destroy() noexcept
	{
		if (m_data == nullptr) {
			return;
		}

		m_data->~T();
		m_data = nullptr;
	}

	/*!
	 * \return A pointer to the contents of the buffer.
	 * \pre    An object is stored in the buffer.
	 */
	[[nodiscard]] constexpr pointer data() noexcept
	{
		assert(m_data != nullptr);
		return m_data;
	}

	/*!
	 * \return A pointer to the contents of the buffer.
	 * \pre    An object is stored in the buffer.
	 */
	[[nodiscard]] constexpr const_pointer data() const noexcept
	{
		assert(m_data != nullptr);
		return m_data;
	}

	//! \return True if the buffer is empty, false otherwise.
	[[nodiscard]] constexpr bool empty() const noexcept
	{
		return m_data == nullptr;
	}

private:
	// NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays,hicpp-avoid-c-arrays,modernize-avoid-c-arrays)
	alignas(T) std::byte m_storage[sizeof(T)];
	T* m_data = nullptr;
};
}  // namespace libecl::containers

#endif
