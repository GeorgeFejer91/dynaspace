#include "VibrationController.h"

VibrationController::VibrationController(JavaVM* vm, jobject obj) : javaVM(vm), mainActivityObj(obj) {}

void VibrationController::vibrate(long duration) {
    JNIEnv* env = nullptr;
    javaVM->AttachCurrentThread(&env, nullptr);

    jclass mainActivityClass = env->GetObjectClass(mainActivityObj);
    jmethodID vibrateMethodID = env->GetMethodID(mainActivityClass, "vibratePhone", "(J)V");

    env->CallVoidMethod(mainActivityObj, vibrateMethodID, duration);

    javaVM->DetachCurrentThread();
}
