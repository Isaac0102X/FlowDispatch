#ifndef FLOWDISPATCH_SRC_INCLUDE_PLATFORM_LINUX_HEADER_H_
#define FLOWDISPATCH_SRC_INCLUDE_PLATFORM_LINUX_HEADER_H_

#include <string>
#include <vector>
using namespace std;
typedef std::string string_t;
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <fstream>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
//#include <dlfcn.h>

//#include "utility/Convertor.hpp"
//#include "codeconverter.h"
//
typedef void* DllHandle;
//#define FILE_NAME_MAX_LENGTH 256;
//typedef HMODULE   MODULE_HANDLE;

#include "Commoninclude/InspectException.h"

namespace
{
	void browseFiles( const string_t& dir, const string_t& ext, vector<string_t>& full_paths ) //throw(FilePathException)
	{
		typedef string_t::value_type CharT;
	
		//if( ext.empty() )
		//	return;
		DIR *p_dir = opendir( dir.c_str() );
		if( p_dir == NULL )
			return;
	
		chdir( dir.c_str() );
		const int			max_path_size = 256;
		char				path[max_path_size];
	
		struct dirent* 	ent = NULL;
		struct stat 	statbuf;
		while ( NULL != ( ent = readdir( p_dir ) ) )
		{
			lstat( ent->d_name, &statbuf );
			if( S_ISDIR( statbuf.st_mode ) ){
				if( strcmp( ".", ent->d_name ) == 0 || strcmp( "..", ent->d_name ) == 0 )
					continue;
				browseFiles( ent->d_name, ext, full_paths );
			}
			else{
				CharT * find_str = NULL;
				///none ext name
				if( !ext.empty() ){
					if( NULL == ( find_str = strstr( ent->d_name , ext.c_str() ) ) )
						continue;
					if( strlen( find_str ) != ext.size() )
						continue;
				}
	
				getcwd( path, max_path_size );
				strcat( path, "/");
				strcat( path, ent->d_name );
				full_paths.push_back( path );
			}
		}
		chdir( ".." );
		closedir( p_dir );
	
		if ( 0 == full_paths.size() )
		{
			throw FilePathException("Module Path does not exist!");
		}
	}
	
	void browseSubDirs( const string_t& dir, vector<string_t>& dir_names, bool is_full_path ){
		typedef string_t::value_type CharT;
	
		DIR *p_dir = opendir( dir.c_str() );
		if( p_dir == NULL )
			return;
	
		chdir( dir.c_str() );
		const int			max_path_size = 256;
		char				path[max_path_size];
	
		struct dirent* 	ent = NULL;
		struct stat 	statbuf;
		while ( NULL != ( ent = readdir( p_dir ) ) )
		{
			lstat( ent->d_name, &statbuf );
			if( S_ISDIR( statbuf.st_mode ) ){
				if( strcmp( ".", ent->d_name ) == 0 || strcmp( "..", ent->d_name ) == 0 )
					continue;
				if( is_full_path ){
					getcwd( path, max_path_size );
					strcat( path, "/");
					strcat( path, ent->d_name );
					dir_names.push_back( path );
				}
				else
					dir_names.push_back( ent->d_name );
			}
		}
		chdir( ".." );
		closedir( p_dir );
	}
	//
	bool createDir( const string_t& path ){
		//mode_t   mode = 0755
		return 0 == mkdir( path.c_str(), 0755 );
	}
	
	bool removeDir( const string_t& path ){
		return 0 == remove( path.c_str() );
	}
	
	bool removeFile( const string_t& path ){
		return 0 == remove( path.c_str() );
	}
	
	DllHandle loadDll( const string_t& file_name ){
	//#ifdef ARM_LINUX
		//return dlopen( file_name.c_str(), /*RTLD_LAZY/*RTLD_NOW*/RTLD_LAZY|RTLD_GLOBAL|RTLD_DEEPBIND ); //tiny6410
	//	return dlopen( file_name.c_str(), /*RTLD_LAZY/*RTLD_NOW*/RTLD_LAZY|RTLD_GLOBAL );//mini2440
	//#else
		return dlopen( file_name.c_str(), /*RTLD_LAZY/*RTLD_NOW*/RTLD_LAZY );
	//#endif
	}
	
	void freeDll( DllHandle handle ){
		dlclose( handle );
	}
	
	void* getFuncAddress( DllHandle handle, const string_t& func_name ){
		return dlsym( handle, func_name.c_str() );
	}
	
	bool isValid( DllHandle handle ){
		return handle != NULL;
	}
	
	string_t pathSeparator(){
		return "/";
	}
	
	string_t dllExt(){
		return "so";
	}
	
	struct DllManager
	{
		DllManager( const string_t& file_name ) : file_name_( file_name ){
				handle_ = loadDll( file_name );
			}
	
			bool isValid(){
				return ::isValid( handle_ );
			}
	
			void* getFunc( const string_t& func_name ){
				return getFuncAddress( handle_, func_name );
			}
	
			const string_t& fileName() const{
				return file_name_;
			}
	
			~DllManager(){
				freeDll( handle_ );
			}
	
		private:
			DllHandle	handle_;
			string_t		file_name_;
	};
	
	long timeInt32(){
		static time_t cur_time;
		time( &cur_time );
		return (long)cur_time;
	}
	
	string_t getModuleDirectory(){
		static int const maxbufsize = 1024;
		char buf[ maxbufsize ];
		int count = readlink( "/proc/self/exe", buf, maxbufsize );
		if ( count < 0 || count >= maxbufsize ){
			return "";
		}
		buf[ count ] = '\0';
		string_t path( buf );
		path = path.substr( 0, path.find_last_of( "/" ) );
		return path;
	}
	
	///
	/// wait modify!
	///
	string_t getModuleDirectoryW(){
		return getModuleDirectory();
	}
	
	void time2Str( time_t t, string_t& str_time, string_t time_format = "%Y-%m-%d %H:%M:%S" ){
		static const int n = 80;
		struct tm* tmp = localtime( &t );
		char buffer [n];
		strftime( buffer, n, time_format.c_str(), tmp );
		str_time.assign( buffer );
	}
	
	time_t intToCTime( int year, int month, int day, int hour, int mi, int ss ){
		tm tm_tmp;
		memset( &tm_tmp, 0, sizeof(tm) );
		tm_tmp.tm_year = year;
		tm_tmp.tm_year = (tm_tmp.tm_year - 1970 ) + 70;
		tm_tmp.tm_mon  = month - 1;
		tm_tmp.tm_mday = day;
		tm_tmp.tm_hour = hour;
		tm_tmp.tm_min  = mi;
		tm_tmp.tm_sec  = ss;
		return mktime( &tm_tmp );
	}
	
	
	time_t strToTime(char * sz_time,string_t time_format = "%4d-%2d-%2d %2d:%2d:%2d")
	{  
		struct tm tm1;  
		time_t t;  
		memset(&tm1,0,sizeof(tm));		//给tm结构赋初值，防止传入字符串不合法报错
		sscanf(sz_time,time_format.c_str() ,
			&tm1.tm_year,  
			&tm1.tm_mon,  
			&tm1.tm_mday,  
			&tm1.tm_hour,  
			&tm1.tm_min,  
			&tm1.tm_sec);               
		tm1.tm_year -= 1900;  
		tm1.tm_mon --;  
		tm1.tm_isdst=-1;    
		t = mktime(&tm1);  
		return t;  
	} 
	
	bool fileExist( const string_t& file_path ){
		return 0 == access( file_path.c_str(), F_OK );
	}
	
	bool fileCopy( const string_t& res_file_path, const string_t& desc_file_path ){
		string_t command = "cp -f " + res_file_path + " " + desc_file_path;
		return system( command.c_str() );  //ls -l
	}
	//
	template<typename T>
	void relpaceVector( const vector<T>& source, vector<T>& desc ){
		desc.resize( source.size() );
		memcpy( &desc[0], &source[0], sizeof(T) * source.size() );
	}
	
	void memoryZero( void* p, int length ){
		memset( p, 0, length );
	}
	
	void threadSleep( int ms ){
		usleep( ms * 1000 );
	}
	
	std::vector<unsigned char> currentTime(){
		time_t t;
		time( &t );
		tm *p = localtime( &t );
	
		std::vector<unsigned char> data;
		unsigned char msec[2];
		int ms = p->tm_sec * 1000;//
		DtxyNet::Utility::IToA<int,unsigned char>( ms, msec, 2);
	
		data.push_back( msec[1] ); //m_second
		data.push_back( msec[0] ); //m_second
		data.push_back( p->tm_min ); //m_second
		data.push_back( p->tm_hour ); //m_second
		data.push_back( p->tm_mday ); //m_second
		data.push_back( p->tm_mon + 1 ); //m_second
		data.push_back( p->tm_year - 100 ); //m_second
	
		return data;
	}
	
	string_t utf8ToAnsi( const char* ptr_utf)
	{
		CodeConverter code_con;
		char* str = NULL;
		code_con.Utf8ToGB2312((char*)ptr_utf,strlen(ptr_utf),&str);
		string_t result( str );
		delete[] str;
		return result;
	}
	
	
	bool setSysTime( time_t t ){
		struct timeval tv;
		struct timezone tz;
		tz.tz_minuteswest = 0;
		tz.tz_dsttime = 0;
		tv.tv_sec = t;
	    tv.tv_usec = 0;
		return settimeofday (&tv , &tz) == 0;		//成功执行时，返回0
	}
}

#endif