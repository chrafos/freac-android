#ifndef H_FREAC_ANDROID_JNI_BRIDGE
#define H_FREAC_ANDROID_JNI_BRIDGE

#include <jni.h>
#include <string>

namespace freac
{
	namespace JniBridge
	{
		JavaVM	*GetJavaVM();
		jobject	 GetBridgeObject();

		std::string JStringToUtf8(JNIEnv *env, jstring str);
		jstring     Utf8ToJString(JNIEnv *env, const char *utf8);
	};
};

#endif
