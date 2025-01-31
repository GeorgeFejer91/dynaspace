#ifndef VIBRATION_CONTROLLER_H
#define VIBRATION_CONTROLLER_H

#include <jni.h>

class VibrationController {
public:
    VibrationController(JavaVM* vm, jobject mainActivityObj);
    void vibrate(long duration);

private:
    JavaVM* javaVM;
    jobject mainActivityObj;
};

#endif // VIBRATION_CONTROLLER_H
