#ifndef FLOWDISPATCH_SRC_INCLUDE_PLATFORM_WINDOWS_HEADER_H_
#define FLOWDISPATCH_SRC_INCLUDE_PLATFORM_WINDOWS_HEADER_H_

#include <string>
#include <vector>
using namespace std;
typedef std::string string_t;
#include <windows.h>
#include <direct.h>
#include <stdio.h>
#include <io.h> 
#include <time.h>


#include <fstream>
#include <assert.h>
#include <regex>

typedef HINSTANCE DllHandle;
#define FILE_NAME_MAX_LENGTH 256;
typedef HMODULE   ModuleHandle;

#pragma warning(disable : 4996)


#include "Commoninclude/InspectException.h"
#include "Commoninclude/utility.hpp"

namespace
{
	std::basic_string<WCHAR> getModuleDirectoryW()
	{
		WCHAR slash[2] = { '\\' };
		WCHAR cache[512];
		::GetModuleFileNameW(NULL, cache, 512);
		std::basic_string<WCHAR> dir(cache);
		dir = dir.substr(0, dir.find_last_of(slash));
		return dir;
	}
	
	void browseFiles(const string_t& ext, vector<string_t>& full_paths)
	{
		struct __finddata64_t	file;
		long long				handle;
		const int			max_path_size = 256;
		char				path[max_path_size];
	
		handle = (long long)_findfirst64("*", &file);
		if (handle == -1)
			return;
		do
		{
			if (file.attrib & _A_SUBDIR) //is dir
			{
				if (file.name[0] != '.') // dir name is '.' or  '..'
				{
					_chdir(file.name); //enter path				
					browseFiles(ext, full_paths);//go on
					_chdir(".."); //return prev dir
				}
			}
			else
			{
				if (!ext.empty())
				{
					//if( NULL == strstr( file.name , ext.c_str() ) )
					string_t&& reg_match = "^[a-zA-Z0-9_-]+\\" + ext + "$";
					if (!regCheck(file.name, std::regex(reg_match)))
						continue;
				}
				_getcwd(path, max_path_size);
				strcat(path, "\\");
				strcat(path, file.name);
				full_paths.push_back(path);
			}
		} while (!_findnext64(handle, &file));
		_findclose(handle);
	}
	
	void browseFiles(const string_t& dir, const string_t& ext, vector<string_t>& full_paths)
	{
		auto res = _chdir(dir.c_str());
		browseFiles(ext, full_paths);
		_chdir("..");
		if (0 == full_paths.size())
		{
			throw FilePathException("Module Path does not exist!");
		}
	}
	
	void browseSubDir(vector<string_t>& dir_names, bool is_full_path)
	{
		struct _finddata_t	file;
		long				handle = -1;
		const int			max_path_size = 256;
		char				path[max_path_size];
	
		handle = (long)_findfirst("*", &file);
		if (handle == -1)
			return;
		do
		{
			if (file.attrib & _A_SUBDIR) //is dir
			{
				if (file.name[0] != '.') // dir name is '.' or  '..'
				{
					if (is_full_path)
					{
						_getcwd(path, max_path_size);
						strcat(path, "\\");
						strcat(path, file.name);
						dir_names.push_back(path);
					}
					else
					{
						dir_names.push_back(file.name);
					}
				}
			}
		} while (!_findnext(handle, &file));
		_findclose(handle);
	}
	
	void browseSubDirs(const string_t& dir, vector<string_t>& dir_names, bool is_full_path)
	{
		_chdir(dir.c_str());
		browseSubDir(dir_names, is_full_path);
		_chdir("..");
	}
	
	time_t intToCTime(int year, int month, int day, int hour, int mi, int ss)
	{
		tm tm_tmp;
		ZeroMemory(&tm_tmp, sizeof(tm));
		tm_tmp.tm_year = year;
		tm_tmp.tm_year = (tm_tmp.tm_year - 1970) + 70;
		tm_tmp.tm_mon = month - 1;
		tm_tmp.tm_mday = day;
		tm_tmp.tm_hour = hour;
		tm_tmp.tm_min = mi;
		tm_tmp.tm_sec = ss;
		return mktime(&tm_tmp);
	}
	
	
	int getFileLen(string_t file_name)
	{
		FILE* fp;
		if ((fp = fopen(file_name.c_str(), "r")) == NULL)
		{
			//fclose(fp);
			return 0;
		}
		int length = filelength(fileno(fp));
		fclose(fp);
		return length;
	}
	
	bool fileReadOnly(string_t file_name, void* data, size_t& data_len, bool is_binary = false )
	{
		//打开文件
		string_t file_mode;
		if (is_binary)
			file_mode = "rb";
		else
			file_mode = "rt";
		FILE* h_file = fopen(file_name.c_str(), file_mode.c_str());
		if (h_file == NULL)
		{
			return false;
		}
		size_t read_size{0};//实际读入的字符数
		//循环读取文件字节数
		while (read_size < data_len)
		{
			//当前循环写入的字节数
			size_t curr_read_size = fread((char*)data + read_size, sizeof(unsigned char), data_len - read_size, h_file);
			if (curr_read_size == 0)
				break;
			read_size += curr_read_size;
		}
		data_len = read_size;
		fclose(h_file);
		return true;
	}
	
	
	bool fileWriteOnly(string_t file_name, void* data, size_t data_len, bool is_binary = false)
	{
		//打开文件
		string_t file_mode;
		if (is_binary)
			file_mode = "wb";
		else
			file_mode = "wt";
		FILE* h_file = fopen(file_name.c_str(), file_mode.c_str());
		if (h_file == NULL)
		{
			return false;
		}
		size_t write_size{0};//实际读入的字符数
		//循环读取文件字节数
		while (write_size < data_len)
		{
			//当前循环写入的字节数
			size_t curr_write_size = fwrite((char*)data + write_size, sizeof(unsigned char), data_len - write_size, h_file);
			if (curr_write_size == 0)
				break;
			write_size += curr_write_size;
		}
		fclose(h_file);
		return true;
	}
	
	time_t strToTime( char * sz_time,string_t time_format = "%4d-%2d-%2d %2d:%2d:%2d")
	{
		struct tm tm1;
		time_t t;
		memset(&tm1, 0, sizeof(tm));		//给tm结构赋初值，防止传入字符串不合法报错
		sscanf(sz_time, time_format.c_str(),
			&tm1.tm_year,
			&tm1.tm_mon,
			&tm1.tm_mday,
			&tm1.tm_hour,
			&tm1.tm_min,
			&tm1.tm_sec);
		tm1.tm_year -= 1900;
		tm1.tm_mon--;
		tm1.tm_isdst = -1;
		t = mktime(&tm1);
		return t;
	}
	
	bool setSysTime( time_t t )
	{
		struct tm* tmp = localtime(&t);
		SYSTEMTIME systm;
		systm.wYear = tmp->tm_year + 1900;
		systm.wMonth = tmp->tm_mon + 1;
		systm.wDay = tmp->tm_mday;
		systm.wHour = tmp->tm_hour;
		systm.wMinute = tmp->tm_min;
		systm.wSecond = tmp->tm_sec;
		systm.wMilliseconds = 0;
		return SetLocalTime(&systm);
	}
	
	/*[[gnu::always_inline]]*/ inline bool isDirExist(string_t sz_directory)
	{
		DWORD dw_attr=GetFileAttributesA(sz_directory.c_str());
		if(0xFFFFFFFF==dw_attr)
			return false;
		return (FILE_ATTRIBUTE_DIRECTORY&dw_attr)!=0;
	}
	
	auto createDir( const string_t& path )
	{
		Sleep( 100 );
		return CreateDirectoryA( path.c_str(), NULL );
	}
	
	
	auto getModuleDirectory()
	{
		CHAR cache[256];
		::GetModuleFileNameA( NULL, cache, 256 );
		string_t dir( cache );
		return dir.substr( 0, dir.find_last_of( "\\" ) );
	}
	void time2Str( time_t t, string_t& str_time, string_t time_format = "%Y-%m-%d %H:%M:%S" )
	{
		static const int n = 80;
		if( t < 0 ) t = 0;
		struct tm* tmp = localtime( &t );
		char buffer [n];
		strftime( buffer, n, time_format.c_str(), tmp );
		str_time.assign( buffer );
	}
	
	auto removeDir( const string_t& path )
	{
		Sleep( 100 );
		int result = RemoveDirectoryA( path.c_str() );	
		return result;
	}
	
	auto removeFile( const string_t& path )
	{
		Sleep( 100 );
		return DeleteFileA( path.c_str() );
	}
	
	DllHandle loadDll( const string_t& file_name )
	{
		return LoadLibraryA( file_name.c_str() );
		//return LoadLibraryW(file_name.c_str());
	}
	
	void freeDll( DllHandle handle )
	{
		FreeLibrary( handle );
	}
	
	void* getFuncAddress( DllHandle handle, const string_t& func_name )
	{
		return (void*)GetProcAddress( handle, func_name.c_str() );
	}
	
	bool isValid( DllHandle handle )
	{
		return handle != NULL;
	}
	
	string_t pathSeparator()
	{
		return "\\";
	}
	
	string_t dllExt()
	{
		return "dll";
	}
	
	long timeInt32()
	{
		static time_t cur_time;
		time( &cur_time );
		return (long)cur_time;
	}
	
	void fileTimeToTimeT(  FILETIME  ft,  time_t  *t  )
	{   
	   ULARGE_INTEGER            ui;  
	   ui.LowPart            =  ft.dwLowDateTime;  
	   ui.HighPart            =  ft.dwHighDateTime;  
	   //LONGLONG ll            =  ft.dwHighDateTime  <<  ( 32 + ft.dwLowDateTime );  
	   *t            =  ((LONGLONG)(ui.QuadPart  -  116444736000000000)  /  10000000);  
	}
	
	bool fileExist( const string_t& file_path )
	{
		_WIN32_FIND_DATAA find_file_data;
		memset( &find_file_data, 0, sizeof( find_file_data ) );	
		return INVALID_HANDLE_VALUE != FindFirstFileA( file_path.c_str(), &find_file_data );
	}
	
	auto fileCopy( const string_t& desc_file_path, const string_t& res_file_name )
	{
		return CopyFileA( desc_file_path.c_str(), res_file_name.c_str(), true );
	}
	
	template<typename T>
	inline void relpaceVector( const vector<T>& source, vector<T>& desc )
	{
		desc.resize( source.size() );                            
		memcpy( &desc[0], &source[0], sizeof(T) * source.size() );
	}
	
	void memoryZero( void* p, int length )
	{	
		memset( p, 0, length );
	}
	
	void threadSleep(int ms)
	{
		Sleep(ms);
	}
	
	std::string errMsg()
	{
		 char lp_msg_buf[100];
		FormatMessageA(
	        FORMAT_MESSAGE_ALLOCATE_BUFFER | 
	        FORMAT_MESSAGE_FROM_SYSTEM,
	        NULL,
	        GetLastError(),
	        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
	        (lp_msg_buf),
	        0, NULL );
		return std::string(lp_msg_buf);
	}
	
	struct DllManager
	{
		DllManager( const string_t& file_name ) : file_name_( file_name )
		{
			handle_ = loadDll( file_name );
			if ( NULL == handle_ )
			{
				throw DllException(errMsg());
			}
		}
	
		bool isValid(){
			return ::isValid( handle_ );
		}
	
		void* getFunc( const string_t& func_name )
		{
			auto p_fn = getFuncAddress( handle_, func_name );
			if ( nullptr == p_fn )
			{
				throw DllException(errMsg());
			}
			else
			{
				return p_fn;
			}
		}
	
		const string_t& fileName() const{
			return file_name_;
		}
	
		~DllManager()
		{
			assert(isValid());
			freeDll( handle_ );
		}
	
	private:
		DllHandle	handle_;
		string_t		file_name_;
	};
}

#endif