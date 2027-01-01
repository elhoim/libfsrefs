/*
 * Tools fsrefsinfo program test program
 *
 * Copyright (C) 2012-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_STRING_H ) || defined( WINAPI )
#include <string.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#if defined( WINAPI )
#include <io.h>
#endif

#include "fsrefs_test_function_hooks.h"
#include "fsrefs_test_functions.h"
#include "fsrefs_test_libcerror.h"
#include "fsrefs_test_libcnotify.h"
#include "fsrefs_test_libfsrefs.h"
#include "fsrefs_test_macros.h"
#include "fsrefs_test_memory.h"
#include "fsrefs_test_rwlock.h"
#include "fsrefs_test_unused.h"

#include "../fsrefstools/fsrefstools_getopt.h"
#include "../fsrefstools/fsrefstools_signal.h"
#include "../fsrefstools/info_handle.h"

#if defined( __GNUC__ ) && !defined( LIBFSREFS_DLL_IMPORT )
#include "../libfsrefs/libfsrefs_volume.h"
#endif

/* The fsrefsinfo program is compiled with its main function renamed
 * to fsrefsinfo_main or fsrefsinfo_wmain
 */
#undef main
#undef wmain

extern info_handle_t *fsrefsinfo_info_handle;
extern int fsrefsinfo_abort;

extern void fsrefsinfo_signal_handler(
             fsrefstools_signal_t signal );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
extern int fsrefsinfo_wmain(
            int argc,
            wchar_t * const argv[] );

#define fsrefs_test_tools_fsrefsinfo_main	fsrefsinfo_wmain

#else
extern int fsrefsinfo_main(
            int argc,
            char * const argv[] );

#define fsrefs_test_tools_fsrefsinfo_main	fsrefsinfo_main

#endif /* defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

#if defined( WINAPI ) && !defined( __CYGWIN__ )
#define fsrefs_test_dup( file_descriptor )		_dup( file_descriptor )
#define fsrefs_test_dup2( file_descriptor, other )	_dup2( file_descriptor, other )
#define fsrefs_test_close( file_descriptor )		_close( file_descriptor )
#define fsrefs_test_fileno( stream )			_fileno( stream )
#else
#define fsrefs_test_dup( file_descriptor )		dup( file_descriptor )
#define fsrefs_test_dup2( file_descriptor, other )	dup2( file_descriptor, other )
#define fsrefs_test_close( file_descriptor )		close( file_descriptor )
#define fsrefs_test_fileno( stream )			fileno( stream )
#endif

#define FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME		"fsrefs_test_tools_fsrefsinfo.raw"
#define FSREFS_TEST_TOOLS_FSREFSINFO_OUTPUT_SIZE	8192

/* The captured standard output and error of the last run
 */
char fsrefs_test_tools_fsrefsinfo_output[ FSREFS_TEST_TOOLS_FSREFSINFO_OUTPUT_SIZE ];
char fsrefs_test_tools_fsrefsinfo_error_output[ FSREFS_TEST_TOOLS_FSREFSINFO_OUTPUT_SIZE ];

/* The redirected streams
 */
FILE *fsrefs_test_tools_fsrefsinfo_output_stream = NULL;
FILE *fsrefs_test_tools_fsrefsinfo_error_stream  = NULL;
int fsrefs_test_tools_fsrefsinfo_saved_stdout    = -1;
int fsrefs_test_tools_fsrefsinfo_saved_stderr    = -1;

/* Closes the redirected streams and the saved file descriptors
 */
void fsrefs_test_tools_fsrefsinfo_close_capture(
      void )
{
	if( fsrefs_test_tools_fsrefsinfo_saved_stdout != -1 )
	{
		fsrefs_test_close(
		 fsrefs_test_tools_fsrefsinfo_saved_stdout );

		fsrefs_test_tools_fsrefsinfo_saved_stdout = -1;
	}
	if( fsrefs_test_tools_fsrefsinfo_saved_stderr != -1 )
	{
		fsrefs_test_close(
		 fsrefs_test_tools_fsrefsinfo_saved_stderr );

		fsrefs_test_tools_fsrefsinfo_saved_stderr = -1;
	}
	if( fsrefs_test_tools_fsrefsinfo_output_stream != NULL )
	{
		fclose(
		 fsrefs_test_tools_fsrefsinfo_output_stream );

		fsrefs_test_tools_fsrefsinfo_output_stream = NULL;
	}
	if( fsrefs_test_tools_fsrefsinfo_error_stream != NULL )
	{
		fclose(
		 fsrefs_test_tools_fsrefsinfo_error_stream );

		fsrefs_test_tools_fsrefsinfo_error_stream = NULL;
	}
}

/* Redirects stdout and stderr to temporary files
 * Returns 1 if successful or -1 on error
 */
int fsrefs_test_tools_fsrefsinfo_start_capture(
     void )
{
	fsrefs_test_tools_fsrefsinfo_output_stream = tmpfile();
	fsrefs_test_tools_fsrefsinfo_error_stream  = tmpfile();

	if( ( fsrefs_test_tools_fsrefsinfo_output_stream == NULL )
	 || ( fsrefs_test_tools_fsrefsinfo_error_stream == NULL ) )
	{
		goto on_error;
	}
	fflush(
	 stdout );
	fflush(
	 stderr );

	fsrefs_test_tools_fsrefsinfo_saved_stdout = fsrefs_test_dup(
	                                             fsrefs_test_fileno(
	                                              stdout ) );
	fsrefs_test_tools_fsrefsinfo_saved_stderr = fsrefs_test_dup(
	                                             fsrefs_test_fileno(
	                                              stderr ) );

	if( ( fsrefs_test_tools_fsrefsinfo_saved_stdout == -1 )
	 || ( fsrefs_test_tools_fsrefsinfo_saved_stderr == -1 ) )
	{
		goto on_error;
	}
	if( fsrefs_test_dup2(
	     fsrefs_test_fileno(
	      fsrefs_test_tools_fsrefsinfo_output_stream ),
	     fsrefs_test_fileno(
	      stdout ) ) == -1 )
	{
		goto on_error;
	}
	if( fsrefs_test_dup2(
	     fsrefs_test_fileno(
	      fsrefs_test_tools_fsrefsinfo_error_stream ),
	     fsrefs_test_fileno(
	      stderr ) ) == -1 )
	{
		fsrefs_test_dup2(
		 fsrefs_test_tools_fsrefsinfo_saved_stdout,
		 fsrefs_test_fileno(
		  stdout ) );

		goto on_error;
	}
	return( 1 );

on_error:
	fsrefs_test_tools_fsrefsinfo_close_capture();

	return( -1 );
}

/* Restores stdout and stderr and reads the captured data
 */
void fsrefs_test_tools_fsrefsinfo_stop_capture(
      void )
{
	size_t read_count = 0;

	fflush(
	 stdout );
	fflush(
	 stderr );

	fsrefs_test_dup2(
	 fsrefs_test_tools_fsrefsinfo_saved_stdout,
	 fsrefs_test_fileno(
	  stdout ) );
	fsrefs_test_dup2(
	 fsrefs_test_tools_fsrefsinfo_saved_stderr,
	 fsrefs_test_fileno(
	  stderr ) );

	rewind(
	 fsrefs_test_tools_fsrefsinfo_output_stream );

	read_count = fread(
	              fsrefs_test_tools_fsrefsinfo_output,
	              1,
	              FSREFS_TEST_TOOLS_FSREFSINFO_OUTPUT_SIZE - 1,
	              fsrefs_test_tools_fsrefsinfo_output_stream );

	fsrefs_test_tools_fsrefsinfo_output[ read_count ] = 0;

	rewind(
	 fsrefs_test_tools_fsrefsinfo_error_stream );

	read_count = fread(
	              fsrefs_test_tools_fsrefsinfo_error_output,
	              1,
	              FSREFS_TEST_TOOLS_FSREFSINFO_OUTPUT_SIZE - 1,
	              fsrefs_test_tools_fsrefsinfo_error_stream );

	fsrefs_test_tools_fsrefsinfo_error_output[ read_count ] = 0;

	fsrefs_test_tools_fsrefsinfo_close_capture();
}

/* Resets the command line option parser
 */
void fsrefs_test_tools_fsrefsinfo_reset_options(
      void )
{
#if defined( __GLIBC__ )
	optind = 0;
#else
	optind = 1;
#endif
}

/* Runs the fsrefsinfo main function with captured output
 * If attempts_before_fail is set it is used to make a function fail during the run
 * and function_failed is set to 1 if the function was made to fail or 0 if not
 * Returns the exit status or -1 on error
 */
int fsrefs_test_tools_fsrefsinfo_run_with_failure(
     int argc,
     system_character_t * const argv[],
     int *attempts_before_fail,
     int number_of_attempts,
     int *function_failed )
{
	int exit_status = 0;

	fsrefs_test_tools_fsrefsinfo_reset_options();

	if( fsrefs_test_tools_fsrefsinfo_start_capture() != 1 )
	{
		return( -1 );
	}
	/* Set the counter after the capture has been started so it only applies to fsrefsinfo
	 */
	if( attempts_before_fail != NULL )
	{
		*attempts_before_fail = number_of_attempts;
	}
	exit_status = fsrefs_test_tools_fsrefsinfo_main(
	               argc,
	               argv );

	if( attempts_before_fail != NULL )
	{
		*function_failed      = (int) ( *attempts_before_fail == -1 );
		*attempts_before_fail = -1;
	}
	fsrefs_test_tools_fsrefsinfo_stop_capture();

	return( exit_status );
}

/* Runs the fsrefsinfo main function with captured output
 * Returns the exit status or -1 on error
 */
int fsrefs_test_tools_fsrefsinfo_run(
     int argc,
     system_character_t * const argv[] )
{
	return( fsrefs_test_tools_fsrefsinfo_run_with_failure(
	         argc,
	         argv,
	         NULL,
	         0,
	         NULL ) );
}

/* Writes a synthetic volume file with a number of leading zero bytes
 * Returns 1 if successful or -1 on error
 */
int fsrefs_test_tools_fsrefsinfo_write_volume_file(
     size_t leading_size )
{
	libcerror_error_t *error = NULL;
	FILE *file_stream        = NULL;
	uint8_t *volume_data     = NULL;
	size_t data_index        = 0;
	size_t volume_data_size  = 0;
	int result               = 1;

	if( fsrefs_test_build_synthetic_volume_data(
	     &volume_data,
	     &volume_data_size,
	     &error ) != 1 )
	{
		libcerror_error_free(
		 &error );

		return( -1 );
	}
	file_stream = file_stream_open(
	               FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	if( file_stream == NULL )
	{
		result = -1;
	}
	else
	{
		for( data_index = 0;
		     data_index < leading_size;
		     data_index++ )
		{
			if( fputc(
			     0,
			     file_stream ) == EOF )
			{
				result = -1;
			}
		}
		if( file_stream_write(
		     file_stream,
		     volume_data,
		     volume_data_size ) != volume_data_size )
		{
			result = -1;
		}
		if( file_stream_close(
		     file_stream ) != 0 )
		{
			result = -1;
		}
	}
	memory_free(
	 volume_data );

	return( result );
}

/* Tests the fsrefsinfo main function with the command line options
 * Returns 1 if successful or 0 if not
 */
int fsrefs_test_tools_fsrefsinfo_main_options(
     void )
{
	system_character_t *argv_help[ 3 ]      = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-h" ), NULL };
	system_character_t *argv_invalid[ 3 ]   = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-Z" ), NULL };
	system_character_t *argv_no_source[ 2 ] = { _SYSTEM_STRING( "fsrefsinfo" ), NULL };
	system_character_t *argv_version[ 3 ]   = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-V" ), NULL };
	int result                              = 0;

	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_help );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "usage",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "Usage: fsrefsinfo" ) );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_version );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "copyright",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "Copyright" ) );

	FSREFS_TEST_ASSERT_IS_NULL(
	 "usage",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "Usage: fsrefsinfo" ) );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_invalid );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "Invalid argument: -Z" ) );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          1,
	          argv_no_source );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "Missing source volume." ) );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the fsrefsinfo main function with a source volume
 * Returns 1 if successful or 0 if not
 */
int fsrefs_test_tools_fsrefsinfo_main_source(
     void )
{
	system_character_t *argv_hierarchy[ 5 ]      = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-v" ), _SYSTEM_STRING( "-H" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
	system_character_t *argv_invalid_offset[ 5 ] = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-o" ), _SYSTEM_STRING( "bogus" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
	system_character_t *argv_missing[ 3 ]        = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "fsrefs_test_tools_fsrefsinfo.missing" ), NULL };
	system_character_t *argv_offset[ 5 ]         = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-o" ), _SYSTEM_STRING( "512" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
	system_character_t *argv_volume[ 3 ]         = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
	int result                                   = 0;

	result = fsrefs_test_tools_fsrefsinfo_write_volume_file(
	          0 );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_volume );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "volume information",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "Serial number\t\t\t: 1122334455667788" ) );

	FSREFS_TEST_ASSERT_IS_NULL(
	 "file system hierarchy",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "file.txt" ) );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          4,
	          argv_hierarchy );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "file system hierarchy",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "file.txt" ) );

	/* An unsupported volume offset falls back to 0
	 */
	result = fsrefs_test_tools_fsrefsinfo_run(
	          4,
	          argv_invalid_offset );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "Unsupported volume offset defaulting to: 0." ) );

	/* The volume is not found without the volume offset
	 */
	result = fsrefs_test_tools_fsrefsinfo_write_volume_file(
	          512 );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_volume );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	result = fsrefs_test_tools_fsrefsinfo_run(
	          4,
	          argv_offset );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "volume information",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_output,
	  "Serial number\t\t\t: 1122334455667788" ) );

	/* Test error cases
	 */
	result = fsrefs_test_tools_fsrefsinfo_run(
	          2,
	          argv_missing );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "Unable to open: fsrefs_test_tools_fsrefsinfo.missing." ) );

	remove(
	 FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME );

	return( 1 );

on_error:
	remove(
	 FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME );

	return( 0 );
}

#if defined( HAVE_FSREFS_TEST_RWLOCK_HOOK )

/* Runs the fsrefsinfo main function with the calls of a lock function failing in turn,
 * starting after the minimum number of attempts, until the error message is printed
 * Note that more calls can be needed when separate shared libraries, such as libcdata,
 * are used, since these have their own locks
 * Returns 1 if successful or 0 if not
 */
int fsrefs_test_tools_fsrefsinfo_run_with_lock_failures(
     int argc,
     system_character_t * const argv[],
     int *attempts_before_fail,
     int minimum_number_of_attempts,
     const char *error_message )
{
	const char *message    = NULL;
	int function_failed    = 0;
	int number_of_attempts = minimum_number_of_attempts;
	int result             = 0;

	while( message == NULL )
	{
		result = fsrefs_test_tools_fsrefsinfo_run_with_failure(
		          argc,
		          argv,
		          attempts_before_fail,
		          number_of_attempts,
		          &function_failed );

		if( function_failed == 0 )
		{
			break;
		}
		FSREFS_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		message = strstr(
		           fsrefs_test_tools_fsrefsinfo_error_output,
		           error_message );

		number_of_attempts++;
	}
	/* The lock function cannot be made to fail if the first call did not fail
	 */
	if( number_of_attempts > minimum_number_of_attempts )
	{
		FSREFS_TEST_ASSERT_IS_NOT_NULL(
		 "error message",
		 message );
	}
	return( 1 );

on_error:
	return( 0 );
}

#endif /* defined( HAVE_FSREFS_TEST_RWLOCK_HOOK ) */

#if defined( FSREFS_TEST_FUNCTION_HOOKS ) || defined( HAVE_FSREFS_TEST_MEMORY ) || defined( HAVE_FSREFS_TEST_RWLOCK_HOOK )

/* Tests the fsrefsinfo main function with functions failing
 * Returns 1 if successful or 0 if not
 */
int fsrefs_test_tools_fsrefsinfo_main_functions_fail(
     void )
{
	system_character_t *argv_volume[ 3 ]    = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
	int result                              = 0;

#if defined( FSREFS_TEST_FUNCTION_HOOKS ) || defined( HAVE_FSREFS_TEST_MEMORY )
	int function_failed                     = 0;
#endif

#if defined( HAVE_FSREFS_TEST_RWLOCK_HOOK )
	system_character_t *argv_hierarchy[ 4 ] = { _SYSTEM_STRING( "fsrefsinfo" ), _SYSTEM_STRING( "-H" ), _SYSTEM_STRING( FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME ), NULL };
#endif

	result = fsrefs_test_tools_fsrefsinfo_write_volume_file(
	          0 );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( FSREFS_TEST_FUNCTION_HOOKS )

	result = fsrefs_test_tools_fsrefsinfo_run_with_failure(
	          2,
	          argv_volume,
	          &fsrefs_test_setvbuf_attempts_before_fail,
	          0,
	          &function_failed );

	if( function_failed != 0 )
	{
		FSREFS_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		FSREFS_TEST_ASSERT_IS_NOT_NULL(
		 "error message",
		 strstr(
		  fsrefs_test_tools_fsrefsinfo_error_output,
		  "Unable to initialize output settings." ) );
	}
#endif /* defined( FSREFS_TEST_FUNCTION_HOOKS ) */

#if defined( HAVE_FSREFS_TEST_MEMORY )

	result = fsrefs_test_tools_fsrefsinfo_run_with_failure(
	          2,
	          argv_volume,
	          &fsrefs_test_malloc_attempts_before_fail,
	          0,
	          &function_failed );

	if( function_failed != 0 )
	{
		FSREFS_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		FSREFS_TEST_ASSERT_IS_NOT_NULL(
		 "error message",
		 strstr(
		  fsrefs_test_tools_fsrefsinfo_error_output,
		  "Unable to initialize info handle." ) );
	}
#endif /* defined( HAVE_FSREFS_TEST_MEMORY ) */

#if defined( HAVE_FSREFS_TEST_RWLOCK_HOOK )

	result = fsrefs_test_tools_fsrefsinfo_run_with_lock_failures(
	          2,
	          argv_volume,
	          &fsrefs_test_pthread_rwlock_rdlock_attempts_before_fail,
	          0,
	          "Unable to print volume information." );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = fsrefs_test_tools_fsrefsinfo_run_with_lock_failures(
	          3,
	          argv_hierarchy,
	          &fsrefs_test_pthread_rwlock_rdlock_attempts_before_fail,
	          0,
	          "Unable to print file system hierarchy." );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The first 3 write locks are used to open the volume and retrieve its name
	 */
	result = fsrefs_test_tools_fsrefsinfo_run_with_lock_failures(
	          2,
	          argv_volume,
	          &fsrefs_test_pthread_rwlock_wrlock_attempts_before_fail,
	          3,
	          "Unable to close info handle." );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = fsrefs_test_tools_fsrefsinfo_run_with_lock_failures(
	          2,
	          argv_volume,
	          &fsrefs_test_pthread_rwlock_destroy_attempts_before_fail,
	          0,
	          "Unable to free info handle." );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* defined( HAVE_FSREFS_TEST_RWLOCK_HOOK ) */

	remove(
	 FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME );

	return( 1 );

on_error:
	remove(
	 FSREFS_TEST_TOOLS_FSREFSINFO_FILENAME );

	return( 0 );
}

#endif /* defined( FSREFS_TEST_FUNCTION_HOOKS ) || defined( HAVE_FSREFS_TEST_MEMORY ) || defined( HAVE_FSREFS_TEST_RWLOCK_HOOK ) */

#if defined( __GNUC__ ) && !defined( LIBFSREFS_DLL_IMPORT )

/* Tests the fsrefsinfo_signal_handler function
 * Returns 1 if successful or 0 if not
 */
int fsrefs_test_tools_fsrefsinfo_signal_handler(
     void )
{
	libcerror_error_t *error                     = NULL;
	libfsrefs_internal_volume_t *internal_volume = NULL;
	int abort_value                              = 0;
	int result                                   = 0;
	int saved_stdin                              = -1;

#if !defined( WINAPI )
	libfsrefs_io_handle_t *io_handle             = NULL;
#endif

	/* Initialize test
	 */
	libcnotify_stream_set(
	 stderr,
	 NULL );

	fsrefsinfo_abort = 0;

	result = info_handle_initialize(
	          &fsrefsinfo_info_handle,
	          0,
	          &error );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	internal_volume = (libfsrefs_internal_volume_t *) fsrefsinfo_info_handle->input_volume;

	result = fsrefs_test_tools_fsrefsinfo_start_capture();

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The signal handler closes stdin
	 */
	saved_stdin = fsrefs_test_dup(
	               0 );

	/* Test regular cases
	 */
	fsrefsinfo_signal_handler(
	 (fsrefstools_signal_t) 0 );

	abort_value = (int) internal_volume->io_handle->abort;

#if !defined( WINAPI )
	/* Test error cases: signal abort fails and stdin is already closed
	 */
	io_handle                  = internal_volume->io_handle;
	internal_volume->io_handle = NULL;

	fsrefsinfo_signal_handler(
	 (fsrefstools_signal_t) 0 );

	internal_volume->io_handle = io_handle;

#endif /* !defined( WINAPI ) */

	if( saved_stdin != -1 )
	{
		fsrefs_test_dup2(
		 saved_stdin,
		 0 );
		fsrefs_test_close(
		 saved_stdin );
	}
	fsrefs_test_tools_fsrefsinfo_stop_capture();

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "fsrefsinfo_abort",
	 fsrefsinfo_abort,
	 1 );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "abort_value",
	 abort_value,
	 1 );

#if !defined( WINAPI )
	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "unable to signal info handle to abort." ) );

	FSREFS_TEST_ASSERT_IS_NOT_NULL(
	 "error message",
	 strstr(
	  fsrefs_test_tools_fsrefsinfo_error_output,
	  "unable to close stdin." ) );

#endif /* !defined( WINAPI ) */

	/* Clean up
	 */
	result = info_handle_free(
	          &fsrefsinfo_info_handle,
	          &error );

	FSREFS_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsrefsinfo_info_handle != NULL )
	{
		info_handle_free(
		 &fsrefsinfo_info_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBFSREFS_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc FSREFS_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] FSREFS_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc FSREFS_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] FSREFS_TEST_ATTRIBUTE_UNUSED )
#endif
{
	FSREFS_TEST_UNREFERENCED_PARAMETER( argc )
	FSREFS_TEST_UNREFERENCED_PARAMETER( argv )

	FSREFS_TEST_RUN(
	 "fsrefsinfo_main_options",
	 fsrefs_test_tools_fsrefsinfo_main_options );

	FSREFS_TEST_RUN(
	 "fsrefsinfo_main_source",
	 fsrefs_test_tools_fsrefsinfo_main_source );

#if defined( FSREFS_TEST_FUNCTION_HOOKS ) || defined( HAVE_FSREFS_TEST_MEMORY ) || defined( HAVE_FSREFS_TEST_RWLOCK_HOOK )

	FSREFS_TEST_RUN(
	 "fsrefsinfo_main_functions_fail",
	 fsrefs_test_tools_fsrefsinfo_main_functions_fail );

#endif

#if defined( __GNUC__ ) && !defined( LIBFSREFS_DLL_IMPORT )

	FSREFS_TEST_RUN(
	 "fsrefsinfo_signal_handler",
	 fsrefs_test_tools_fsrefsinfo_signal_handler );

#endif

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
