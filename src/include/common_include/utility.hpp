#ifndef FLOWDISPATCH_SRC_INCLUDE_COMMON_INCLUDE_UTILITY_H_
#define FLOWDISPATCH_SRC_INCLUDE_COMMON_INCLUDE_UTILITY_H_

#include <regex>
#include <iterator>
#include <iostream>
#include <type_traits>
#include <sstream>

inline bool regCheck(std::string &&exp, const std::regex& reg) noexcept
{
	return std::regex_match(exp, reg);
}

template<typename ItorT>
void printContainer(const ItorT first, const ItorT last, const char* separate = " ") noexcept
{
	//typedef typename iterator_traits<ItorT>::value_type Ty;
	std::copy( first, last, std::ostream_iterator<decltype(*first)>( std::cout, separate ) );
	std::cout << std::endl;
}

template<typename E>
constexpr typename std::underlying_type<E>::type enumToInt(E enumerator) noexcept
{
	return static_cast<typename std::underlying_type<E>::type>(enumerator);
}

inline bool strToBool(const std::string & str)
{
	bool ret{false};
	istringstream(str) >> boolalpha >> ret;
	return ret;
}

#endif