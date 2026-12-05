#include <shard/libframework/adapters/ArrayAdapter.hpp>

using namespace shard;

ArrayAdapter::ArrayAdapter(ObjectInstance array)
	: m_array(array)
{ }

ArrayAdapter::iterator::iterator(ObjectInstance array, std::int64_t index)
	: m_array(array)
	, m_index(index)
{ }

ArrayAdapter::iterator ArrayAdapter::begin() const
{
	return iterator(m_array, 0);
}

ArrayAdapter::iterator ArrayAdapter::end() const
{
	return iterator(m_array, m_array.array_length());
}

ObjectInstance ArrayAdapter::iterator::operator*() const
{
	return m_array.array_element(m_index);
}

ArrayAdapter::iterator& ArrayAdapter::iterator::operator++()
{
	++m_index;
	return *this;
}

bool ArrayAdapter::iterator::operator==(const iterator& other) const
{
	// the array is compared as well as the index: two walks of different arrays are never at the
	// same position, whatever their indices happen to be
	return m_index == other.m_index && m_array.get_memory() == other.m_array.get_memory();
}

bool ArrayAdapter::iterator::operator!=(const iterator& other) const
{
	return !(*this == other);
}
