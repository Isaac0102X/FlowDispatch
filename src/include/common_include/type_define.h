
#ifndef FLOWDISPATCH_SRC_INCLUDE_COMMON_INCLUDE_TYPE_DEFINE_H_
#define FLOWDISPATCH_SRC_INCLUDE_COMMON_INCLUDE_TYPE_DEFINE_H_

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <memory>

typedef int			ErrorCode;
typedef unsigned short ushort_t;
typedef unsigned int uint_t;
typedef char					char_t;
typedef char* pchar_t;
typedef unsigned char			uchar_t;
typedef unsigned char* puchar_t;
//typedef long	long	LONG;

/// <summary>
/// 统一规范指针定义
/// 默认使用原生指针
/// 但是能用智能指针
/// 就尽量用智能指针
/// 在需要的地方
/// 做模板特化即可
/// </summary>
template<typename T>
struct PointType
{
	typedef T org_t;
	typedef T* ptr_t;
};

class EmptyClass
{
};


///essential data type
enum Binary { Zero = 0, One };

#define SUCCESS Zero;
#define FAILURE One;


typedef std::string string_t;

template<typename T>
using vector_t = std::vector<T>;

typedef bool		is_success_t;


enum class LogLevel : std::uint32_t { Track = 0, Warn, HighWarn, Err, Dead };
enum FramworkPart { CameraGrabber = 0, PlcAgent, Mediator, AlgProcessor, Export, Facade, Main, Logger, Default };

#endif