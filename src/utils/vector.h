#pragma once

namespace mystd
{
	template<typename T>
	class Vector
	{
	public:
		class Iterator
		{
		public:
			Iterator(T* ptr) : m_ptr(ptr) {}
			auto operator*() -> T& { return *m_ptr; }
			auto operator++() -> Iterator& { ++m_ptr; return *this; }
			auto operator!=(const Iterator& other) const -> bool { return m_ptr != other.m_ptr; }
		private:
			T* m_ptr;
		};

		class ReverseIterator
		{
		public:
			ReverseIterator(T* ptr) : m_ptr(ptr) {}
			auto operator*() -> T& { return *m_ptr; }
			auto operator++() -> ReverseIterator& { --m_ptr; return *this; }
			auto operator!=(const ReverseIterator& other) const -> bool { return m_ptr != other.m_ptr; }
		private:
			T* m_ptr;
		};

		Vector() = default;
		Vector(size_t size, const T& value = T{})
			: m_size(size), m_capacity(size)
		{
			m_data = new T[m_capacity];
			for (size_t i = 0; i < m_size; ++i)
			{
				m_data[i] = value;
			}
		}

		Vector(const Vector& other)
			: m_size(other.m_size), m_capacity(other.m_capacity)
		{
			m_data = new T[m_capacity];
			for (size_t i = 0; i < m_size; ++i)
			{
				m_data[i] = other.m_data[i];
			}
		}

		Vector(Vector&& other) noexcept
			: m_data(other.m_data), m_size(other.m_size), m_capacity(other.m_capacity)
		{
			other.m_data = nullptr;
			other.m_size = 0;
			other.m_capacity = 0;
		}

		~Vector()
		{
			clear();
		}

		auto operator=(const Vector& other) -> Vector&
		{
			if (this != &other)
			{
				this->clear();
				m_size = other.m_size;
				m_capacity = other.m_capacity;
				m_data = new T[m_capacity];
				for (size_t i = 0; i < m_size; ++i)
				{
					m_data[i] = other.m_data[i];
				}
			}
			return *this;
		}

		auto operator=(Vector&& other) noexcept -> Vector&
		{
			if (this != &other)
			{
				this->clear();
				m_data = other.m_data;
				m_size = other.m_size;
				m_capacity = other.m_capacity;
				other.m_data = nullptr;
				other.m_size = 0;
				other.m_capacity = 0;
			}
			return *this;
		}

		[[nodiscard]] auto operator[](size_t index) -> T&
		{
			return m_data[index];
		}

		[[nodiscard]] auto operator[](size_t index) const -> const T&
		{
			return m_data[index];
		}

		auto size() const -> size_t { return m_size; }
		auto capacity() const -> size_t { return m_capacity; }
		auto empty() const -> bool { return m_size == 0; }

		auto front() -> T& { return m_data[0]; }
		auto front() const -> const T& { return m_data[0]; }
		auto back() -> T& { return m_data[m_size - 1]; }
		auto back() const -> const T& { return m_data[m_size - 1]; }

		auto begin() -> Iterator { return Iterator{ m_data }; }
		auto begin() const -> Iterator { return Iterator{ m_data }; }
		auto end() -> Iterator { return Iterator{ m_data + m_size }; }
		auto end() const -> Iterator { return Iterator{ m_data + m_size }; }
		auto rbegin() -> ReverseIterator { return ReverseIterator{ m_data + m_size - 1 }; }
		auto rbegin() const -> ReverseIterator { return ReverseIterator{ m_data + m_size - 1 }; }
		auto rend() -> ReverseIterator { return ReverseIterator{ m_data - 1 }; }
		auto rend() const -> ReverseIterator { return ReverseIterator{ m_data - 1 }; }

		void reserve(size_t newCapacity)
		{
			if (newCapacity <= m_capacity)
				return;

			T* newData = new T[newCapacity];
			for (size_t i = 0; i < m_size; ++i)
			{
				newData[i] = m_data[i];
			}
			delete[] m_data;
			m_data = newData;
			m_capacity = newCapacity;
		}

		void resize(size_t newSize, const T& value = T{})
		{
			// TODO: Downsize if newSize < m_size and delete unused elements

			reserve(newSize);
			for (size_t i = m_size; i < newSize; ++i)
			{
				m_data[i] = value;
			}
			m_size = newSize;
		}

		template<typename... Args>
		auto push(Args&&... args) -> T&
		{
			if (m_size >= m_capacity)
			{
				reserve(m_capacity == 0 ? 1 : m_capacity * 2);
			}
			m_data[m_size] = T{ std::forward<Args>(args)... };
			return m_data[m_size++];
		}

		void pop()
		{
			if (m_size > 0)
				m_size--;
		}

		void clear()
		{
			delete[] m_data;
			m_data = nullptr;
			m_size = 0;
			m_capacity = 0;
		}

	private:
		T* m_data = nullptr;
		size_t m_size = 0;
		size_t m_capacity = 0;
	};
}