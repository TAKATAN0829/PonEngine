#include "StringUtility.h"

#include <Windows.h>

namespace StringUtility {

	//===========================================//
	// 文字列変換 string -> wstring
	//===========================================//

	std::wstring ConvertString (const std::string& str) {

		if (str.empty ()) {
			return std::wstring ();
		}

		// 変換後の文字数を取得
		auto sizeNeeded = MultiByteToWideChar (
			CP_UTF8,
			0,
			reinterpret_cast<const char*>(&str[0]),
			static_cast<int>(str.size ()),
			NULL,
			0);

		if (sizeNeeded == 0) {
			return std::wstring ();
		}

		// UTF-16への変換
		std::wstring result (sizeNeeded, 0);

		MultiByteToWideChar (
			CP_UTF8,
			0,
			reinterpret_cast<const char*>(&str[0]),
			static_cast<int>(str.size ()),
			&result[0],
			sizeNeeded);

		return result;
	}

	//===========================================//
	// 文字列変換 wstring -> string
	//===========================================//

	std::string ConvertString (const std::wstring& str) {

		if (str.empty ()) {
			return std::string ();
		}

		// 変換後のバイト数を取得
		auto sizeNeeded = WideCharToMultiByte (
			CP_UTF8,
			0,
			str.data (),
			static_cast<int>(str.size ()),
			NULL,
			0,
			NULL,
			NULL);

		if (sizeNeeded == 0) {
			return std::string ();
		}

		// UTF-8への変換
		std::string result (sizeNeeded, 0);

		WideCharToMultiByte (
			CP_UTF8,
			0,
			str.data (),
			static_cast<int>(str.size ()),
			result.data (),
			sizeNeeded,
			NULL,
			NULL);

		return result;
	}
}
