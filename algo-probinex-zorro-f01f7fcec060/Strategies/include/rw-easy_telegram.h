/**
 * @file easy_telegram.h
 * @author FlorianM
 * @brief Function library for easily composing and sending Telegram  messages with Zorro
 * @version 1.0
 * 
 * Revision History
 *   02.08.2021 - Initial version
 * 
 */

#ifndef EASY_TELEGRAM
#define EASY_TELEGRAM

#include <default.c> // default (trading) functions

#define TELEGRAM_MAXLENGTH_SHORTSTRING 256
#define TELEGRAM_MAX_MESSAGESIZE 4096 // given by telegram API
#define TELEGRAM_OUTBUFFERSIZE 5020
#define TELEGRAM_BASEURL "https://api.telegram.org/bot"
#define TELEGRAM_NEWLINE "%0A"

/**
 * @brief Holds context information for sending a Telegram message. For example, chat ID and api key, as well as 
 *        URL, message, and data buffer information.
 */
typedef struct
{
	bool is_initialized;						   //< True, if INI information were read successfully, False otherwise.
	char chat_id[TELEGRAM_MAXLENGTH_SHORTSTRING];  //< Contains the Telegram address of the sender as loaded from the INI file.
	char api_key[TELEGRAM_MAXLENGTH_SHORTSTRING];  //< Contains the user name for the SMPT server authentication as loaded.
	char outbuffer_url[TELEGRAM_MAX_MESSAGESIZE];  //< Buffer to ease composition of needed strings right before making the HTTP request.
	char outbuffer_data[TELEGRAM_OUTBUFFERSIZE];   //< Buffer to ease composition of needed strings right before making the HTTP request.
	char message_buffer[TELEGRAM_MAX_MESSAGESIZE]; //<The buffer for composing the Telegram message.
	bool is_verbose;							   //< If true, debugging output is generated.
} TELEGRAMHANDLE;

/**
 * @brief Initializes chat_id and api_key from INI file.
 * 
 * @param handle Destination Telegram handle structure to hold context information.
 * @param inifile The INI file to load the api key and chat id from.
 * @return int Returns 0 if information were loaded successfully, -1 otherwise.
 */
int telegram_initialize(TELEGRAMHANDLE *handle, char *inifile)
{
	int returncode = 0;
	if ((NULL != inifile) && (file_length(inifile) > 0))
	{
		// read ini file
		const string setup = file_content(inifile);

		strcpy(handle->chat_id, strtext(setup, "chat_id", ""));
		strcpy(handle->api_key, strtext(setup, "api_key", ""));

		strcpy(handle->outbuffer_url, "");
		strcpy(handle->message_buffer, "");
		strcpy(handle->outbuffer_data, "");

		// sanity checks
		if ((strlen(handle->chat_id) == 0) ||
			(strlen(handle->api_key) == 0))
		{
			returncode = -1;
			handle->is_initialized = false;
		}
		else
		{
			handle->is_initialized = true;
		}
	}
	else
	{
		handle->is_initialized = false;
		printf("\n[easy_telegram.h] Could not load ini file %s", inifile);
		returncode = -1;
	}

	if (handle->is_verbose)
	{
		printf("\n[easy_telegram.h] initialize\nchat_id = %s\napi_key = %s\nis_initialized = %d", handle->chat_id, handle->api_key, handle->is_initialized);
	}

	return returncode;
}

/**
 * @brief Adds a new line without line break to the Telegram message buffer.
 * 
 * @param handle Pointer to an TELEGRAMHANDLE instance 
 * @param newline The text that should be added to the Telegram message buffer.
 * @return int 1, if the tet was added. -1, if the text was not added due to a full message buffer.
 */
int telegram_add_line_nobreak(TELEGRAMHANDLE *handle, char *newline)
{
	int returncode = 1;
	if ((strlen(handle->message_buffer) + strlen(newline)) < TELEGRAM_MAX_MESSAGESIZE)
	{
		strcat(handle->message_buffer, newline);
	}
	else
	{
		returncode = -1;
	}
	return returncode;
}

/**
 * @brief Adds a new line with line break at the end to the Telegram message buffer. 
 * 
 * @param handle Pointer to an TELEGRAMHANDLE instance 
 * @param newline The text that should be added to the Telegram message buffer.
 * @return int 1, if the tet was added. -1, if the text was not added due to a full message buffer.
 */
int telegram_add_line(TELEGRAMHANDLE *handle, char *newline)
{
	int returncode = -1;
	if (telegram_add_line_nobreak(handle, newline) != -1)
	{
		returncode = telegram_add_line_nobreak(handle, TELEGRAM_NEWLINE);
	}
	return returncode;
}

/**
 * @brief Clears the Telegram message buffer
 * 
 * @param handle Pointer to an TELEGRAMHANDLE instance
 */
void telegram_clear(TELEGRAMHANDLE *handle)
{
	strcpy(handle->message_buffer, "");
}

/**
 * @brief Sends the message that is currently in the handle as Telegram message.
 * 
 * @param handle The TELEGRAMHANDLE structure that contains the message information.
 * @return int Returns 0 if the message was sent successful, -1 otherwise.
 */
int telegram_send(TELEGRAMHANDLE *handle)
{
	int returncode = -1;
	if (handle->is_verbose)
	{
		printf("\n[easy_telegram.h] message_buffer: %s", handle->message_buffer);
	}
	if ((handle->is_initialized) && (strlen(handle->message_buffer) > 0))
	{
		strcpy(handle->outbuffer_url, "");
		strcat(handle->outbuffer_url, TELEGRAM_BASEURL);
		strcat(handle->outbuffer_url, handle->api_key);
		strcat(handle->outbuffer_url, "/sendMessage");

		strcpy(handle->outbuffer_data, "");
		strcat(handle->outbuffer_data, "parse_mode=HTML&chat_id=");
		strcat(handle->outbuffer_data, handle->chat_id);
		strcat(handle->outbuffer_data, "&text=");
		strcat(handle->outbuffer_data, handle->message_buffer);

		const int conid = http_send(handle->outbuffer_url, handle->outbuffer_data, 0);
		http_free(conid);

		if (handle->is_verbose)
		{
			printf("\n[easy_telegram.h] send:\nurl: %s\ndata: %s\nID: %d", handle->outbuffer_url, handle->outbuffer_data, conid);
		}

		telegram_clear(handle);
	}
	return returncode;
}

int telegram_add_and_send(TELEGRAMHANDLE *handle, char *message)
{
	int returnValue = -1;

	if (telegram_add_line_nobreak(handle, message) != -1)
	{
		returnValue = telegram_send(handle);
	}
	else
	{
		returnValue = -1;
	}

	return returnValue;
}

/**
 * @brief Sends a test Telegram message with some testing text.
 * 
 * @param handle Pointer to an TELEGRAMHANDLE instance 
 * @return int 0 in case of an error, otherwise != 0.
 */
int telegram_test(TELEGRAMHANDLE *handle)
{
	telegram_add_line(handle, "<b>Avoid the <u>Mortal Sins</u></b>");
	telegram_add_line(handle, " - Do not trade too often.");
	telegram_add_line(handle, " - Do not trade too big.");
	telegram_add_line(handle, " - Do not try to be a hero.");
	telegram_add_line(handle, "");
	telegram_add_line(handle, "<b><i>But ...</i></b>");
	telegram_add_line(handle, "");
	telegram_add_line(handle, " - Embrace the Mayhem");
	telegram_add_line(handle, " - Pick the Easy Games");
	telegram_add_line(handle, " - Be Humble");
	telegram_add_line(handle, " - Run it like a Business");
	telegram_add_line(handle, " - Trade more Sh*t");
	telegram_add_line(handle, "");
	telegram_add_line(handle, "Good luck!");

	const int success = telegram_send(handle);
	return success;
}

#endif // EASY_TELEGRAM
