#include "tps1689.h"
#include <errno.h>

#define PEC_BYTE
//#define I2C_DEBUG

unsigned int get_m(uint8_t command_id)
{
    switch (command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return 1166;
    case VIREF:
        return 7111;
    case VIN_OV_FLT:
        return 3984;
    case VIN_OV_WARN:
        return 3554;
    case VIN_UV_WARN:
    case VIN_UV_FLT:
    case VOUT_PGTH:
    case VOUT_UV_WARN:
        return 2906;
    case OT_WARN:
        return 35;
    default:
        return 0;
    }
}

int get_b(uint8_t command_id)
{
    switch (command_id)
    {
    case VIREF:
        return -2133;
    case VIN_OV_FLT:
        return -63750;
    case VIN_OV_WARN:
        return -56854;
    case OT_WARN:
        return 8005;
    case READ_VIN:
    case READ_VOUT:
    case VIN_UV_WARN:
    case VIN_UV_FLT:
    case VOUT_PGTH:
    case VOUT_UV_WARN:
    default:
        return 0;
    }
}

int get_R(uint8_t command_id)
{
    switch (command_id)
    {
    case READ_VIN:
    case READ_VOUT:
    case VIREF:
    case OT_WARN:
        return -2;
    case VIN_OV_WARN:
    case VIN_OV_FLT:
    case VIN_UV_FLT:
    case VOUT_PGTH:
    case VIN_UV_WARN:
    case VOUT_UV_WARN:
        return -3;
    default:
        return 0;
    }
}

void callOutCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onOutChanged", "(Z)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    Efuse *efuse = i2c_device->device;
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (efuse->op & 0x80 ? JNI_TRUE : JNI_FALSE));
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callOutCallback\n");
    exit(1);
#endif
}

void callClrFltCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onClrFlt", "()V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    Efuse *efuse = i2c_device->device;
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callClrFltCallback\n");
    exit(1);
#endif
}

double getDval(uint8_t cmd, uint16_t val) {
    int m = get_m(cmd);
    int b = get_b(cmd);
    int R = get_R(cmd);
    double dVal = ((pow(10, -R) * val) - b) / m;
    return dVal;
}

uint16_t get_ins_delay_ms(uint8_t reg_byte) {
    return ((uint16_t[]){0,10,50,100,200,300,400,500})[reg_byte & 0x07];
}

void callRstCfgCallback(I2c_device *i2c_device)
{
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute config values
    
    double insDly = get_ins_delay_ms(efuse->insDly) * 1000; // give sim in micro seconds
    double ocTimer = efuse->ocTimer * 160; // give sim in micro seconds

    double vIref = getDval(VIREF, efuse->vIref);
    double vInOvFlt = getDval(VIN_OV_FLT, efuse->vInOvFlt);
    double vInOvWrn = getDval(VIN_OV_WARN, efuse->vInOvWrn);
    double vInUvFlt = getDval(VIN_UV_FLT, efuse->vInUvFlt);
    double vInUvWrn = getDval(VIN_UV_WARN, efuse->vInUvWrn);
    double vOutUvWrn = getDval(VOUT_UV_WARN, efuse->vOutUvWrn);
    double vOutPgTh = getDval(VOUT_PGTH, efuse->vOutPgTh);
    

    //double otWrn = getDval(efuse->command_id, efuse->otWarn);
#ifndef IS_PROC
    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "rstCfg", "(DDDDDDDDD)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, 
        (jdouble) insDly, 
        (jdouble) ocTimer, 
        (jdouble) vIref,
        (jdouble) vInOvFlt,
        (jdouble) vInOvWrn,
        (jdouble) vInUvFlt,
        (jdouble) vInUvWrn,
        (jdouble) vOutUvWrn,
        (jdouble) vOutPgTh
    );
    (*jvm)->DetachCurrentThread(jvm);
#endif
}

void callVIrefCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vIref = getDval(efuse->command_id, efuse->vIref);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onVIrefChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vIref);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callVIrefCallback!\n");
    exit(1);
#endif
}

void callvInOvFltCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vInOvFlt = getDval(efuse->command_id, efuse->vInOvFlt);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvInOvFltChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vInOvFlt);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callvInOvFltCallback!\n");
    exit(1);
#endif
}

void callvInOvWrnCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vInOvWrn = getDval(efuse->command_id, efuse->vInOvWrn);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvInOvWrnChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vInOvWrn);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callvInOvWrnCallback!\n");
    exit(1);
#endif
}

void callvInUvFltCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vInUvFlt = getDval(efuse->command_id, efuse->vInUvFlt);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvInUvFltChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vInUvFlt);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callvInUvFltCallback!\n");
    exit(1);
#endif
}

void callvInUvWrnCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vInUvWrn = getDval(efuse->command_id, efuse->vInUvWrn);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvInUvWrnChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vInUvWrn);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callvInUvWrnCallback!\n");
    exit(1);
#endif
}

void callvOutUvWrnCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vOutUvWrn = getDval(efuse->command_id, efuse->vOutUvWrn);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvOutUvWrnChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vOutUvWrn);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callvOutUvWrnCallback!\n");
    exit(1);
#endif
}

void callotWrnCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double otWrn = getDval(efuse->command_id, efuse->otWarn);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onOtWrnChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) otWrn);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callotWrnCallback!\n");
    exit(1);
#endif
}

void callInsDlyCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double insDly = get_ins_delay_ms(efuse->insDly) * 1000; // give sim in micro seconds

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onInsDlyChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) insDly);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callInsDlyCallback!\n");
    exit(1);
#endif
}

void callOcTimerCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double ocTimer = efuse->ocTimer * 160; // give sim in micro seconds

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onOcTimerChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) ocTimer);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callOcTimerCallback!\n");
    exit(1);
#endif
}

void callvOutPgThCallback(I2c_device *i2c_device)
{
#ifndef IS_PROC
    JNIEnv *env = i2c_device->i2c_bus->env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);
    Efuse *efuse = i2c_device->device;
    // compute viref value
    double vOutPgTh = getDval(efuse->command_id, efuse->vOutPgTh);

    jclass cls = (*env)->GetObjectClass(env, i2c_device->jinstance);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onvOutPgThChanged", "(D)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    
    (*env)->CallVoidMethod(env, i2c_device->jinstance, callbackMethod, (jdouble) vOutPgTh);
    (*jvm)->DetachCurrentThread(jvm);
#else
    printf("TODO tps1689 callOcTimerCallback!\n");
    exit(1);
#endif
}

// Helpers Begin

void crc8_smbus(Efuse *efuse, uint8_t data)
{
    uint8_t poly = 0x07; // x^8 + x^2 + x + 1

    efuse->crc ^= data;
    for (uint8_t bit = 0; bit < 8; bit++)
    {
        if (efuse->crc & 0x80)
        {
            efuse->crc = ((efuse->crc << 1) ^ poly) & 0xFF;
        }
        else
        {
            efuse->crc = (efuse->crc << 1) & 0xFF;
        }
    }
    // printf("CRC: %d, dat: %d\n", currEfuse->crc, data);
    // return crc;
}

uint16_t getUval(uint8_t cmd, double val) {
    int m = get_m(cmd);
    int b = get_b(cmd);
    int R = get_R(cmd);
    uint16_t fY = ((m * val) + b) * pow(10, R);
    return fY;
}

uint16_t getRegVal(bool update, uint8_t command_id, Efuse *efuse)
{
    switch (command_id)
    {
    case READ_VIN:
        if (update)
        {
            uint16_t fY = getUval(command_id, efuse->VinJava);
            // send computed value
            efuse->Vin = fY; // prevent inadvert update!
        }
        return efuse->Vin;
    case READ_VOUT:
        if (update)
        {
            uint16_t fY = getUval(command_id, efuse->VoutJava);
            // send computed value
            efuse->Vout = fY; // prevent inadvert update!
        }
        return efuse->Vout;
    case READ_IIN:
        if (update)
        {
            // formula missing for IIN?
            // uint16_t fY = ((m * currEfuse->VinCurrJava) + b) * pow(10, R);
            // send computed value
            // currEfuse->VinCurr = fY; // prevent inadvert update!

            efuse->VinCurr = (int)round(efuse->VinCurrJava);
        }
        return efuse->VinCurr;
    case STATUS_WORD:
        return efuse->statusWord;
    case VIN_OV_WARN:
        return efuse->vInOvWrn;
    case VIN_OV_FLT:
        return efuse->vInOvFlt;
    case VIN_UV_FLT:
        return efuse->vInUvFlt;
    case VIN_UV_WARN:
        return efuse->vInUvWrn;
    case VOUT_UV_WARN:
        return efuse->vOutUvWrn;
    case VOUT_PGTH:
        return efuse->vOutPgTh;
    case OT_WARN:
        return efuse->otWarn;
    case FAULT_MASK:
        return efuse->fltMsk;
    case ALERT_MASK:
        return efuse->alrtMsk;
    case STATUS_MFR_SPECIFIC_2:
        return efuse->statusMfr2;
    default:
        return 0;
    }
}

uint8_t getLowByte(Efuse *efuse)
{
    return (uint8_t)(getRegVal(true, efuse->command_id, efuse) & 0x00FF);
}

uint8_t getHighByte(Efuse *efuse)
{
    return (uint8_t)(getRegVal(false, efuse->command_id, efuse) >> 8);
}

void setRegValue(Efuse *efuse, uint8_t command_id, uint8_t val, bool high) {
    switch (command_id)
    {
    case VIN_OV_WARN:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_vInOvWrn = (efuse->recv_vInOvWrn & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_vInOvWrn = (efuse->recv_vInOvWrn & 0xFF00) | val;
        }
        break;
    case VIN_OV_FLT:
        if (high) {
            // Clear the high byte, then set it
            efuse->vInOvFltRecv = (efuse->vInOvFltRecv & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->vInOvFltRecv = (efuse->vInOvFltRecv & 0xFF00) | val;
        }
        break;
    case VIN_UV_WARN:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_vInUvWrn = (efuse->recv_vInUvWrn & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_vInUvWrn = (efuse->recv_vInUvWrn & 0xFF00) | val;
        }
        break;
     case VOUT_UV_WARN:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_vOutUvWrn = (efuse->recv_vOutUvWrn & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_vOutUvWrn = (efuse->recv_vOutUvWrn & 0xFF00) | val;
        }
        break;
    case VIN_UV_FLT:
        if (high) {
            // Clear the high byte, then set it
            efuse->vInUvFltRecv = (efuse->vInUvFltRecv & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->vInUvFltRecv = (efuse->vInUvFltRecv & 0xFF00) | val;
        }
        break;
    case VOUT_PGTH:
        if (high) {
            // Clear the high byte, then set it
            efuse->vOutPgThRecv = (efuse->vOutPgThRecv & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->vOutPgThRecv = (efuse->vOutPgThRecv & 0xFF00) | val;
        }
        break;
    case OT_WARN:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_otWarn = (efuse->recv_otWarn & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_otWarn = (efuse->recv_otWarn & 0xFF00) | val;
        }
        break;
    case FAULT_MASK:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_fltMsk = (efuse->recv_fltMsk & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_fltMsk = (efuse->recv_fltMsk & 0xFF00) | val;
        }
        break;
    case ALERT_MASK:
        if (high) {
            // Clear the high byte, then set it
            efuse->recv_alrtMsk = (efuse->recv_alrtMsk & 0x00FF) | ((uint16_t)val << 8);
        } else {
            // Clear the low byte, then set it
            efuse->recv_alrtMsk = (efuse->recv_alrtMsk & 0xFF00) | val;
        }
        break;
    default:
        printf("setRegValue UNKNOWN command!\n");
    }
}

void setLowByte(Efuse *efuse, uint8_t val) {
    setRegValue(efuse, efuse->command_id, val, false);
}

void setHighByte(Efuse *efuse, uint8_t val) {
    setRegValue(efuse, efuse->command_id, val, true);
}

uint8_t getRegByteVal(uint8_t command_id, Efuse *efuse)
{
    switch (command_id)
    {
    case OPERATION:
        return efuse->op;
    case SMBA_FLTb_CONFIG:
        return efuse->smbaFltCfg;
    case STATUS_BYTE:
        return (efuse->statusWord & 0xFF);
    case STATUS_CML:
        return efuse->statusCml;
    case STATUS_MFR_SPECIFIC:
        return efuse->statusMfr;
    case STATUS_IN:
        return efuse->statusIn;
    case STATUS_OUT:
        return efuse->statusOut;
    case MFR_WRITE_PROTECT:
        return efuse->mfrWriteProtect;
    case VIREF:
        return efuse->vIref;
    case OC_TIMER:
        return efuse->ocTimer;
    case RETRY_CONFIG:
        return efuse->retryConfig;
    case INS_DLY:
        return efuse->insDly;
    }
    return 0;
}

void setRegByteVal(uint8_t val, uint8_t command_id, Efuse *efuse)
{
    switch (command_id)
    {
    case MFR_WRITE_PROTECT:
#ifdef PEC_BYTE
        efuse->recv_mfrWriteProtect = val;
#else
        efuse->mfrWriteProtect = val;
#endif
        return;
    case OPERATION:
#ifdef PEC_BYTE
        efuse->recv_op = val;
#else
        efuse->op = val;
#endif
        return;
    case SMBA_FLTb_CONFIG:
        efuse->recv_smbaFltCfg = val;
        return;
    case VIREF:
#ifdef PEC_BYTE
        efuse->recv_vIref = val;
#else
        efuse->vIref = val;
#endif
        return;
    case OC_TIMER:
#ifdef PEC_BYTE
        efuse->recv_ocTimer = val;
#else
        efuse->ocTimer = val;
#endif
        return;
    case RETRY_CONFIG:
#ifdef PEC_BYTE
        efuse->recv_retryConfig = val;
#else
        efuse->retryConfig = val;
#endif
        return;
    case INS_DLY:
#ifdef PEC_BYTE
        efuse->recv_insDly = val;
#else
        efuse->insDly = val;
#endif
        return;
    }
    // return 0;
}

unsigned int cmd_type(unsigned int cmd)
{
    switch (cmd)
    {
    case READ_VIN:
    case READ_VOUT:
    case READ_IIN:
    case STATUS_WORD:
    case STATUS_MFR_SPECIFIC_2:
        return READ_WORD;
    case STATUS_BYTE:
    case STATUS_CML:
    case STATUS_IN:
    case STATUS_OUT:
    case STATUS_MFR_SPECIFIC:
        return READ_BYTE;
    case OPERATION:
    case SMBA_FLTb_CONFIG:
    case VIREF:
    case OC_TIMER:
    case RETRY_CONFIG:
    case INS_DLY:
    case MFR_WRITE_PROTECT:
        return READ_WRITE_BYTE;
    case VIN_OV_WARN:
    case VIN_OV_FLT:
    case VIN_UV_WARN:
    case VIN_UV_FLT:
    case VOUT_PGTH:
    case VOUT_UV_WARN:
    case OT_WARN:
    case FAULT_MASK:
    case ALERT_MASK:
        return READ_WRITE_WORD;
    case CLEAR_FAULTS:
    case RESTORE_FACTORY_DEFAULTS:
        return SEND_BYTE;
    default:
        printf("INVALID CMD: %d\n", cmd);
    }
    return INVALID;
}

// Helpers End

bool tps1689_addr_match(I2c_device *i2c_device, uint8_t val)
{
    Efuse *efuse = i2c_device->device;
    if (efuse->addr == I2C_A1_GET_AD(val))
    {
#ifdef I2C_DEBUG
        printf("[Serial] Addr Match!\n");
#endif
        if (val & 1)
        {
            efuse->recv = false;
        }
        else
        {
            efuse->recv = true; // slave recv
        }
        // update crc
#ifdef PEC_BYTE
        crc8_smbus(efuse, val);
#endif
        // send an ack
        send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
        // Sleep(RESP_SLP);

        if (!efuse->recv)
        {
#ifdef I2C_DEBUG
            printf("Master expecting data from slave!\n");
#endif
            switch (cmd_type(efuse->command_id))
            {
            case READ_WORD:
            case READ_WRITE_WORD:

                if (efuse->xmit_count == 1)
                {
                    // send low byte
                    // send low byte
                    uint8_t byte_to_send = getLowByte(efuse);
#ifdef PEC_BYTE
                    crc8_smbus(efuse, byte_to_send);
#endif
                    send_to_serial(byte_to_send, i2c_device->i2c_bus);
                    efuse->xmit_count++;
                }
                else
                {
                    printf("[Serial] Word Invalid xmit count on slave address match tx: %d?\n", efuse->xmit_count);
                    exit(1);
                }

                break;
            case READ_WRITE_BYTE:
            case READ_BYTE:
#ifdef I2C_DEBUG
                printf("Read write byte! MASTER \n");
#endif
                if (efuse->xmit_count == 1)
                {
                    // send low byte
                    // send an ack
                    uint8_t byte_to_send = getRegByteVal(efuse->command_id, efuse);
#ifdef PEC_BYTE
                    crc8_smbus(efuse, byte_to_send);
#endif
#ifdef I2C_DEBUG
                    printf("Sending val: %d\n", byte_to_send);
#endif
                    send_to_serial(byte_to_send, i2c_device->i2c_bus);
                    efuse->xmit_count++;
                }
                else
                {
                    printf("[Serial] Byte Invalid xmit count on slave address match tx: %d?\n", efuse->xmit_count);
                    exit(1);
                }
                break;

            default:
                printf("[Serial] UNKNOWN command type for cmd: %d?\n", efuse->command_id);
                exit(1);
            }
        }
        return true;
    }
    return false;
}

void tps1689_io(I2c_device *i2c_device, uint8_t val)
{
    Efuse *efuse = i2c_device->device;
    if (efuse->recv)
    {
        bool ack = true;
        // TBD PEC Byte
        switch (efuse->xmit_count)
        {
        case 0:                                      // first is always subaddress
            if (cmd_type(val) == INVALID) {
                efuse->statusCml |= STATUS_CML_INV_CMD_MSK;
                efuse->statusWord |= (STATUS_BYTE_CML_ERR_MSK);
                ack = false;
                break;
            }
            efuse->command_id = val;                 // How to know if we wait for a repeated start for write command?
#ifdef PEC_BYTE
            crc8_smbus(efuse, val);
#endif
            break;
        case 1:

            switch (cmd_type(efuse->command_id))
            {
            case SEND_BYTE:
                if (val == efuse->crc)
                {
                    // send an ack
                    send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
                }
                else
                {
                    // send an ack
                    send_signal_to_serial(I2C_NACK, i2c_device->i2c_bus);
                    //printf("CRC DID NOT MATCH!!!!\n");
                    //exit(1); // for now exit...
                    // send an nack

                    /* Flushes the command code and any received data */
                    efuse->command_id = 0x0;
                    efuse->recv_op = efuse->op;
                    efuse->statusCml |= STATUS_CML_INV_PEC;
                    efuse->statusWord |= (STATUS_BYTE_CML_ERR_MSK);
                    /* TBD
                     * Sets the CML_ERR bit in the STATUS_BYTE register
                     * Sets the INV_PEC bit in the STATUS_CML register
                     * Notifies the controller of a fault condition by pulling the SMBA# line low
                     */
                }
                break;
            case READ_WRITE_BYTE:
                setRegByteVal(val, efuse->command_id, efuse);
#ifdef PEC_BYTE
                crc8_smbus(efuse, val);
#endif
                break;
            case READ_WRITE_WORD:
                setLowByte(efuse, val);
#ifdef PEC_BYTE
                crc8_smbus(efuse, val);
#endif
                break;
            default:
                printf("[Serial] UNKNOWN command type for tx xmit count cmd: %d, xmit: %d?\n", efuse->command_id, efuse->xmit_count);
                Sleep(50);
                exit(1);
            }
            break;
        case 2:

            switch (cmd_type(efuse->command_id))
            {
#ifdef PEC_BYTE
            case READ_WRITE_BYTE:
                // crc byte
                if (val == efuse->crc)
                {
                    // send an ack
                    send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
                }
                else
                {
                    send_signal_to_serial(I2C_NACK, i2c_device->i2c_bus);
                    //printf("CRC DID NOT MATCH!!!!\n");
                    //exit(1); // for now exit...
                    // send an nack

                    /* Flushes the command code and any received data */
                    efuse->command_id = 0x0;
                    efuse->recv_op = efuse->op;
                    efuse->statusCml |= STATUS_CML_INV_PEC;
                    efuse->statusWord |= (STATUS_BYTE_CML_ERR_MSK);
                    /* TBD
                     * Sets the CML_ERR bit in the STATUS_BYTE register
                     * Sets the INV_PEC bit in the STATUS_CML register
                     * Notifies the controller of a fault condition by pulling the SMBA# line low
                     */
                }

                break;
#endif
            case READ_WRITE_WORD:
                setHighByte(efuse, val);
#ifdef PEC_BYTE
                crc8_smbus(efuse, val);
#endif
                break;
            default:
                printf("[Serial] 1 invalid xmit count for tx cmd: %d, xmit: %d?\n", efuse->command_id, efuse->xmit_count);
                Sleep(50);
                exit(1);
            }
            break;
        case 3:
            switch (cmd_type(efuse->command_id))
            {
#ifdef PEC_BYTE
            case READ_WRITE_WORD:
                // crc byte
                if (val == efuse->crc)
                {
                    // send an ack
                    send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
                }
                else
                {
                   // printf("CRC DID NOT MATCH!!!!\n");
                    send_signal_to_serial(I2C_NACK, i2c_device->i2c_bus);
                    //exit(1); // for now exit...
                    // send an nack

                    /* Flushes the command code and any received data */
                    efuse->command_id = 0x0;
                    efuse->recv_op = efuse->op;
                    efuse->statusCml |= STATUS_CML_INV_PEC;
                    efuse->statusWord |= (STATUS_BYTE_CML_ERR_MSK);
                    /* TBD
                     * Sets the CML_ERR bit in the STATUS_BYTE register
                     * Sets the INV_PEC bit in the STATUS_CML register
                     * Notifies the controller of a fault condition by pulling the SMBA# line low
                     */
                }

                break;
#endif
            default:
                printf("[Serial] 1 invalid xmit count for tx cmd: %d, xmit: %d?\n", efuse->command_id, efuse->xmit_count);
                Sleep(50);
                exit(1);
            }
            break;
        default:
            printf("[Serial] 2 invalid xmit count for tx cmd: %d, xmit: %d?\n", efuse->command_id, efuse->xmit_count);
            Sleep(50);
            exit(1);
        }
        efuse->xmit_count++;
        // send an ack
        if (ack) {
            send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
        } else {
            send_signal_to_serial(I2C_NACK, i2c_device->i2c_bus);
        }
    }
    else
    {
        printf("[Serial] Slave rx while tx, exiting!\n");
        // wait = true;
        exit(1);
        // Sleep(1);
        // wait = true;
    }
}

void clearFaults(Efuse *efuse) {
    efuse->statusCml &= ~(STATUS_CML_INV_CMD_MSK | STATUS_CML_INV_PEC);
    
    /* 
     This bit is the OR of all active bits (except INV_CONFIG_MEM) in the STATUS_CML register
    */
    efuse->statusWord &= ~(STATUS_BYTE_CML_ERR_MSK);

    efuse->statusMfr2 &= ~(STATUS_MFR_SPECIFIC_2_OC_DET_MSK | 
                           STATUS_MFR_SPECIFIC_2_PGOODB_MSK | 
                           STATUS_MFR_SPECIFIC_2_SC_FLT_MSK);
    /*
    This bit is the OR of these bits in the STATUS_MFR_SPECIFIC_2 register – 
    SPFAIL_FLT, SC_FLT, EIN_OF, CABLE_FLT, INIT_DONE, PGOODB
    */
   efuse->statusWord &= ~(STATUS_WORD_UNKNOWN_MSK);

    efuse->statusMfr &= ~(STATUS_MFR_SPECIFIC_EXT_FLT_MSK);
    efuse->statusWord &= ~(STATUS_WORD_MFR_STATUS);

    efuse->statusIn &= ~(STATUS_IN_VIN_OV_WARN_MSK | 
                         STATUS_IN_VIN_OV_FLT_MSK  | 
                         STATUS_IN_VIN_UV_FLT_MSK  |
                         STATUS_IN_VIN_UV_WARN_MSK |
                         STATUS_IN_OC_FLT_MSK);
    efuse->statusOut &= ~(STATUS_OUT_VOUT_UV_WARN_MSK);

    efuse->statusWord &= ~(STATUS_BYTE_VIN_UV_FLT_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK);
    if (!efuse->statusIn) {
        efuse->statusWord &= ~(STATUS_WORD_INPUT_STATUS_MSK);
    }
    if (!efuse->statusOut) {
        efuse->statusWord &= ~(STATUS_WORD_OUT_STATUS_MSK);
    }

    if (efuse->statusWord) {
        efuse->statusWord |= STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK;
    }
}

void rstreFctDflts(Efuse *efuse) {
    efuse->recv_vInUvWrn = efuse->vInUvWrn = 0x008c;
    efuse->recv_vOutUvWrn = efuse->vOutUvWrn = 0x008c;
    efuse->recv_otWarn = efuse->otWarn = 0x007C;
    efuse->recv_pinOvWrn = efuse->pinOvWrn = 0x055;
    efuse->recv_insDly = efuse->insDly = 0x00;
    efuse->recv_vIref = efuse->vIref = 0x32;
    efuse->recv_ocTimer = efuse->ocTimer = 0x14;
    efuse->recv_retryConfig = efuse->retryConfig = 0x84;

    efuse->recv_smbaFltCfg = efuse->smbaFltCfg = 0x00;
    efuse->recv_fltMsk = efuse->fltMsk = 0x0000;
    efuse->recv_alrtMsk = efuse->fltMsk = 0x0100;
    // pm bus addr ?

}

void proc_cmd(uint8_t command_id, I2c_device *i2c_device) {
    Efuse *efuse = i2c_device->device;
    /* proc the command before clearing */
            switch (command_id)
            {
            case MFR_WRITE_PROTECT:
#ifdef PEC_BYTE
                efuse->mfrWriteProtect = efuse->recv_mfrWriteProtect;
#endif      
            case OPERATION:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    (efuse->op != efuse->recv_op)) {
#ifdef PEC_BYTE
                    efuse->op = efuse->recv_op;
#endif
                    callOutCallback(i2c_device);
                }
                break;
            case SMBA_FLTb_CONFIG:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    (efuse->op != efuse->recv_op)) {
                    efuse->smbaFltCfg = efuse->recv_smbaFltCfg;
                }
                break;
            case VIREF:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    (efuse->vIref != efuse->recv_vIref)) {
#ifdef PEC_BYTE
                    efuse->vIref = efuse->recv_vIref;
#endif
                //TODO
                    callVIrefCallback(i2c_device);
                }
                break;
            case OC_TIMER:
#ifdef PEC_BYTE
                efuse->ocTimer = efuse->recv_ocTimer;
#endif
                //TODO
                callOcTimerCallback(i2c_device);
                break;
            case RETRY_CONFIG:
#ifdef PEC_BYTE
                efuse->retryConfig = efuse->recv_retryConfig;
#endif
                //TODO
                //callOutCallback(i2c_device);
                break;
            case INS_DLY:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    efuse->vInOvWrn != efuse->recv_vInOvWrn) {
#ifdef PEC_BYTE
                    efuse->insDly = efuse->recv_insDly;
#endif
                //TODO
                    callInsDlyCallback(i2c_device);
                }
                break;
            case VIN_OV_WARN:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    efuse->vInOvWrn != efuse->recv_vInOvWrn) {
                    efuse->vInOvWrn = efuse->recv_vInOvWrn;
                    callvInOvWrnCallback(i2c_device);
                }
                break;
            case VIN_OV_FLT:
                if (efuse->mfrWriteProtect == 0xA2 &&
                    efuse->vInUvFlt != efuse->vInUvFltRecv) {
                    efuse->vInOvFlt = efuse->vInOvFltRecv;
                    callvInOvFltCallback(i2c_device);
                }
                break;
            case VIN_UV_FLT:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    efuse->vInUvFlt != efuse->vInUvFltRecv) {
                    efuse->vInUvFlt = efuse->vInUvFltRecv;
                    callvInUvFltCallback(i2c_device);
                }
                break;
            case VIN_UV_WARN:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    efuse->vInUvWrn != efuse->recv_vInUvWrn) {
                    efuse->vInUvWrn = efuse->recv_vInUvWrn;
                    callvInUvWrnCallback(i2c_device);
                }
                break;
            case VOUT_UV_WARN:
                if (efuse->mfrWriteProtect == 0xA2 && 
                    efuse->vOutUvWrn != efuse->recv_vOutUvWrn) {
                    efuse->vOutUvWrn = efuse->recv_vOutUvWrn;
                    callvOutUvWrnCallback(i2c_device);
                }
                break;
            case VOUT_PGTH:
                if (efuse->mfrWriteProtect == 0xA2 &&
                    efuse->vOutPgTh != efuse->vOutPgThRecv) {
                    efuse->vOutPgTh = efuse->vOutPgThRecv;
                    callvOutPgThCallback(i2c_device);
                }
                break;
            case OT_WARN:
                if (efuse->mfrWriteProtect == 0xA2 &&
                    efuse->otWarn != efuse->recv_otWarn) {
                    efuse->otWarn = efuse->recv_otWarn;
                    //callotWarnCallback(i2c_device);
                }
                break;
            case CLEAR_FAULTS: // control
                clearFaults(efuse);
                callClrFltCallback(i2c_device);
                break;
            case RESTORE_FACTORY_DEFAULTS:
                if (efuse->mfrWriteProtect == 0xA2) {
                    rstreFctDflts(efuse);
                    callRstCfgCallback(i2c_device);
                }
                break;
            case FAULT_MASK:
                if (efuse->mfrWriteProtect == 0xA2 &&
                    efuse->recv_fltMsk != efuse->fltMsk) {
                    efuse->fltMsk = efuse->recv_fltMsk;
                }
                // TODO check FLTb alrt
                break;
            case ALERT_MASK:
                if (efuse->mfrWriteProtect == 0xA2 &&
                    efuse->recv_fltMsk != efuse->fltMsk) {
                    efuse->fltMsk = efuse->recv_fltMsk;
                }
                // TODO check smba alrt
                break;
            }
}

void tps168_signal(I2c_device *i2c_device, uint8_t val) {
    Efuse *efuse = i2c_device->device;
    switch (val)
    {
    case I2C_STOP: /* TBD Group cmd */
    case I2C_REPEATED_START:
        if (val == I2C_STOP)
        { // for stop clear xmit count
            efuse->xmit_count = 0;
            proc_cmd(efuse->command_id, i2c_device);
#ifdef PEC_BYTE
            efuse->crc = 0x0;
            //  printf("\nCRC reset!\n");
#endif
        }

        i2c_device->i2c_bus->i2c_active_device = NULL; // let it readdress!
                                                     // currEfuse->xmit_count = 0; for stop?
        break;
    case I2C_ACK:

        if (efuse->recv)
        {
            printf("SLAVE RECIEVED ACK WHILE RECIEVING!\n");
            exit(1);
        }

        switch (cmd_type(efuse->command_id))
        {
        case READ_WORD:
        case READ_WRITE_WORD:

            switch (efuse->xmit_count)
            {
            case 2:
            {
                // send low byte
                // send an ack
                uint8_t byte_to_send = getHighByte(efuse); // any byte you want to send
#ifdef PEC_BYTE
                crc8_smbus(efuse, byte_to_send);
#endif
                send_to_serial(byte_to_send, i2c_device->i2c_bus);
                efuse->xmit_count++;
                break;
            }
#ifdef PEC_BYTE
            case 3: // PEC Byte
            {
                efuse->xmit_count++;
                uint8_t byte_to_send = efuse->crc; // any byte you want to send
                send_to_serial(byte_to_send, i2c_device->i2c_bus);
                break;
            }
#endif
            default:
                printf("[Monitor] READ_WORD Invalid xmit count on slave address match tx: %d?\n", efuse->xmit_count);
                exit(1);
            }
            break;
        case READ_WRITE_BYTE:
        case READ_BYTE:
            switch (efuse->xmit_count)
            {
#ifdef PEC_BYTE
            case 2: // PEC Byte
            {
                uint8_t byte_to_send = efuse->crc; // any byte you want to send
                send_to_serial(byte_to_send, i2c_device->i2c_bus);
                efuse->xmit_count++;
                break;
            }
#endif
            default:
                printf("[Monitor] Invalid xmit count on slave address match tx: %d?\n", efuse->xmit_count);
                exit(1);
            }
            break;
        default:
            printf("[Monitor] UNKNOWN command type for cmd: %d?\n", efuse->command_id);
            exit(1);
        }
        break;
    case I2C_NACK: // after master NACK on last byte should come stop
        if (efuse->recv)
        {
            printf("SLAVE RECIEVED NACK WHILE RECIEVING!\n");
            exit(1);
        }
        // CHECK?
        // currEfuse->recv = false;
        efuse->xmit_count = 0;
        break;
    default:
        printf("[Monitor] error: UNKNOWN Signal!!!\n");
        exit(1);
    }
}

void tps168_init(I2c_device *i2c_device)
{
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->command_id = 0x0;
    efuse->recv = false;
    efuse->xmit_count = 0;
    efuse->Vin = 28;
    efuse->op = 0x80;
    efuse->recv_op = 0x80;
    efuse->addr = 0x40;

    // RESISTERS ..
    efuse->recv_mfrWriteProtect = efuse->mfrWriteProtect = 0x0;
    efuse->statusMfr = 0x00;
    efuse->statusMfr2 = 0x0000;

    // TODO CHECK
    rstreFctDflts(efuse);

    //efuses->index = index;
    efuse->crc = 0x0;
}

void printStatusOut(char *result, uint8_t * len, Efuse *efuse)
{
    const char *status_out_ann = "\n\n*********STATUS OUT************";
    size_t local_len = strlen(status_out_ann);
    result = realloc(result, *len + local_len + 1);
    memcpy(result + *len, status_out_ann, local_len + 1);
    *len += local_len;

    if (efuse->statusOut & STATUS_OUT_VOUT_UV_WARN_MSK)
    {
        const char *status_out_vout_uv_warn_ann = "\nVOUT UV warning threshold crossed";
        local_len = strlen(status_out_vout_uv_warn_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_out_vout_uv_warn_ann, local_len + 1);
        *len += local_len;
    }
    else
    {
       //PRINTF("\rVOUT UV warning threshold not crossed\n");
    }
}

void printStatusIn(char *result, uint8_t *len, Efuse *efuse)
{
    const char *status_out_ann = "\n\n*********STATUS IN************";
    size_t local_len = strlen(status_out_ann);
    result = realloc(result, *len + local_len + 1);
    memcpy(result + *len, status_out_ann, local_len + 1);
    *len += local_len;

#if 0
    if (val & STATUS_IN_OP_WARN)
    {
        PRINTF("\rVIN OP warning threshold crossed\n");
    }
    else
    {
        PRINTF("\rVIN OP warning threshold not crossed\n");
    }

    if (val & STATUS_IN_OC_WARN)
    {
        PRINTF("\rIIN crossed OC warning threshold\n");
    }
    else
    {
        PRINTF("\rIIN below OC warning threshold\n");
    }
#endif

    if (efuse->statusIn & STATUS_IN_OC_FLT_MSK)
    {
        const char *status_in_oc_flt_ann = "\nIIN crossed OC Fault threshold crossed (Inrush) or ITIMER expired after IIN crossed OC Fault threshold (steady state)";
        local_len = strlen(status_in_oc_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_in_oc_flt_ann, local_len + 1);
        *len += local_len;
    }

    if (efuse->statusIn & STATUS_IN_VIN_UV_FLT_MSK)
    {
        const char *status_in_vin_uv_flt_ann = "\nVIN UV Fault threshold crossed";
        local_len = strlen(status_in_vin_uv_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_in_vin_uv_flt_ann, local_len + 1);
        *len += local_len;
    }

    if (efuse->statusIn & STATUS_IN_VIN_UV_WARN_MSK)
    {
        const char *status_in_vin_uv_wrn_ann = "\nVIN UV warning threshold crossed";
        local_len = strlen(status_in_vin_uv_wrn_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_in_vin_uv_wrn_ann, local_len + 1);
        *len += local_len;
    }

    if (efuse->statusIn & STATUS_IN_VIN_OV_WARN_MSK)
    {
        const char *status_in_vin_ov_wrn_ann = "\nVIN OV warning threshold crossed";
        local_len = strlen(status_in_vin_ov_wrn_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_in_vin_ov_wrn_ann, local_len + 1);
        *len += local_len;
    }

    if (efuse->statusIn & STATUS_IN_VIN_OV_FLT_MSK)
    {
        const char *status_in_vin_ov_flt_ann = "\nVIN OV Fault threshold crossed";
        local_len = strlen(status_in_vin_ov_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_in_vin_ov_flt_ann, local_len + 1);
        *len += local_len;
    }
}

void printStatusMfrSpecific2(char *result, uint8_t *len, Efuse *efuse)
{
    const char *status_out_ann = "\n\n********* STATUS MFR 2 ************";
    size_t local_len = strlen(status_out_ann);
    result = realloc(result, *len + local_len + 1);
    memcpy(result + *len, status_out_ann, local_len + 1);
    *len += local_len;
    /* Manufacturer Specific status additional information
 The contents of this register are not used to generate any ALERT or FAULT indications */
 
#if 0 // TODO 
    if (val & STATUS_MFR_SPECIFIC_2_CONFIG_NVM_STAT)
    {
        
        PRINTF("\rNVM Not available to be programmed\n ");
    }
    else
    {
        PRINTF("\rNVM Available to be programmed\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_INIT_DONE)
    {
        PRINTF("\rRegister Initialization Complete, All default/Config values loaded into RAM\n ");
    }
    else
    {
        PRINTF("\rRegister Initialization not complete\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_POWER_CYCLE_REC)
    {
        PRINTF("\rDevice has recovered from power cycle\n ");
    }
    else
    {
        PRINTF("\rNormal power up i.e. Device has not recovered from power cycle\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_RETRY_REC)
    {
        PRINTF("\rDevice has recovered from fault through auto-retry\n ");
    }
    else
    {
        PRINTF("\rNormal power up i.e. Device has not recovered from fault through autoretry\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_VIN_CABLE_FAULT)
    {
        PRINTF("\rCable fault detected\n ");
    }
    else
    {
        PRINTF("\rCable fault not detected\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_AVG_DONE)
    {
        PRINTF("\rAverage computation done\n ");
    }
    else
    {
        PRINTF("\rAverage computation ongoing\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_EE_PROG)
    {
        PRINTF("\rExternal EEPROM programmed\n ");
    }
    else
    {
        PRINTF("\rExternal EEPROM not programmed\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_EE_DET)
    {
        PRINTF("\rExternal EEPROM detected\n ");
    }
    else
    {
        PRINTF("\rExternal EEPROM not detected\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_VIN_TRAN)
    {
        PRINTF("\rVIN transient detected\n ");
    }
    else
    {
        PRINTF("\rVIN transient not detected\n");
    }

    if (val & STATUS_MFR_SPECIFIC_2_EIN_OF_WARN)
    {
        PRINTF("\rEIN register overflowed\n ");
    }
    else
    {
        PRINTF("\rEIN register not overflowed\n");
    }
#endif
    if (efuse->statusMfr2 & STATUS_MFR_SPECIFIC_2_OC_DET_MSK)
    {
        const char *status_mfr2_oc_det_ann = "\nIIN crossed OC Fault threshold but ITIMER not expired";
        local_len = strlen(status_mfr2_oc_det_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_mfr2_oc_det_ann, local_len + 1);
        *len += local_len;
    }

    if (efuse->statusMfr2 & STATUS_MFR_SPECIFIC_2_SC_FLT_MSK)
    {
        const char *status_mfr2_sc_flt_ann = "\nSC Fault threshold crossed";
        local_len = strlen(status_mfr2_sc_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_mfr2_sc_flt_ann, local_len + 1);
        *len += local_len;
    }

#if 0
    if (val & STATUS_MFR_SPECIFIC_2_SPFAIL)
    {
        PRINTF("\rSingle point failure detected\n ");
    }
    else
    {
        PRINTF("\rSingle point failure not detected\n");
    }
#endif

    if (efuse->statusMfr2 & STATUS_MFR_SPECIFIC_2_PGOODB_MSK)
    {
        const char *status_mfr2_sc_flt_ann = "\nPGOOD Low";
        local_len = strlen(status_mfr2_sc_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_mfr2_sc_flt_ann, local_len + 1);
        *len += local_len;
    }
}

void printStatusMfrSpecific(char *result, uint8_t *len, Efuse *efuse)
{
    const char *status_out_ann = "\n\n********* STATUS MFR ************";
    size_t local_len = strlen(status_out_ann);
    result = realloc(result, *len + local_len + 1);
    memcpy(result + *len, status_out_ann, local_len + 1);
    *len += local_len;
    /*
    To clear bits in this register, the underlying fault should be removed and a CLEAR_FAULTS command issued.
    */
    if (efuse->statusMfr & STATUS_MFR_SPECIFIC_EXT_FLT_MSK)
    {
        const char *status_mfr_ext_flt_ann = "\nDevice turned off due to SWEN pin being pulled low externally by another device in parallel chain";
        local_len = strlen(status_mfr_ext_flt_ann);
        result = realloc(result, *len + local_len + 1);
        memcpy(result + *len, status_mfr_ext_flt_ann, local_len + 1);
        *len += local_len;
    }
#if 0
    if (val & STATUS_MFR_SPECIFIC_SOA_FLT)
    {
        PRINTF("\rDevice turned off due to SOA limit violation\n");
    }
    else
    {
        PRINTF("\rFET operating within SOA limit\n");
    }

    if (val & STATUS_MFR_SPECIFIC_BB_RAM_FULL)
    {
        PRINTF("\r7 events have been recorded\n");
    }
    else
    {
        PRINTF("\r7 events not yet recorded\n");
    }

    if (val & STATUS_MFR_SPECIFIC_FET_FAULT_DS)
    {
        PRINTF("\rD-S Faultn");
    }
    else
    {
        PRINTF("\rNo D-S Fault\n");
    }

    if (val & STATUS_MFR_SPECIFIC_FET_FAULT_GS)
    {
        PRINTF("\rG-S Fault");
    }
    else
    {
        PRINTF("\rNo G-S Fault\n");
    }

    if (val & STATUS_MFR_SPECIFIC_FET_FAULT_GD)
    {
        PRINTF("\rG-D Fault");
    }
    else
    {
        PRINTF("\rNo G-D Fault\n");
    }
#endif
}

char * printStatus(char * result, uint8_t len, Efuse *efuse) {

    const char *status_word_ann = "\n\n*********STATUS WORD************";
    size_t local_len = strlen(status_word_ann);
    result = realloc(result, len + local_len + 1);
    memcpy(result + len, status_word_ann, local_len + 1);
    len += local_len;

    const char *pgoodb_ann;
    if (efuse->statusWord & STATUS_WORD_PGOODB_MSK)
    {
        pgoodb_ann = ("\nPGOOD de-asserted");
    }
    else
    {
        pgoodb_ann = ("\nPGOOD asserted");
    }

    local_len = strlen(pgoodb_ann);
    result = realloc(result, len + local_len + 1);
    memcpy(result + len, pgoodb_ann, local_len + 1);
    len += local_len;

    if (efuse->statusWord & STATUS_WORD_OUT_STATUS_MSK)
    {
        printStatusOut(result, &len, efuse);
    }
#if 0
    if (efuse->statusWord & STATUS_WORD_IOUT_STATUS_MSK)
    {
        send_fmt(client, "\rActive bits set in the STATUS_IOUT register\n");
    }
    else
    {
        send_fmt(client, "\rNo Active bits set in the STATUS_IOUT register\n");
    }
#endif

    if (efuse->statusWord & STATUS_WORD_INPUT_STATUS_MSK)
    {
        printStatusIn(result, &len, efuse);
    }

    if (efuse->statusWord & STATUS_WORD_MFR_STATUS)
    {

        printStatusMfrSpecific(result, &len, efuse);
    }


    if (efuse->statusWord & STATUS_WORD_UNKNOWN_MSK)
    {
      //  send_fmt(client, "\rAn event other than the ones listed in bits 15:1 has occurred");
    }
    else
    {
      //  send_fmt(client, "\rNo Unkown Event");
    }
    
    return result;
}

char * printStatusLow(Efuse *efuse) {
    char *result = NULL;
    size_t len = 0;
    const char * status_byte_ann =  "*********STATUS BYTE************";
    size_t local_len = strlen(status_byte_ann);
    result = realloc(result, len + local_len + 1);
    memcpy(result + len, status_byte_ann, local_len + 1);
    len += local_len;

    const char * busy_ann;
    if (efuse->statusWord & STATUS_BYTE_BUSY_MSK)
    {
        busy_ann =  "\nDevice is busy";
    }
    else
    {
        busy_ann =  "\nDevice is not busy";
    }

    local_len = strlen(busy_ann);
    result = realloc(result, len + local_len + 1);
    memcpy(result + len, busy_ann, local_len + 1);
    len += local_len;

    const char * fet_off;
    if (efuse->statusWord & STATUS_BYTE_FET_OFF_MSK)
    {
        fet_off = "\nFET gate driver disabled";
    }
    else
    {
        fet_off = "\nFET gate drive enabled";
    }

    local_len = strlen(fet_off);
    result = realloc(result, len + local_len + 1);
    memcpy(result + len, fet_off, local_len + 1);
    len += local_len;

    if (efuse->statusWord & STATUS_BYTE_VIN_UV_FLT_MSK)
    {
        const char * vInUvFltAnn =  "\nVIN UV fault detected";
        local_len = strlen(vInUvFltAnn);
        result = realloc(result, len + local_len + 1);
        memcpy(result + len, vInUvFltAnn, local_len + 1);
        len += local_len;
    }

#if 0
    if (val & STATUS_BYTE_STATUS_TEMP_MASK)
    {
        send_fmt(client, "\rActive bits set in STATUS_TEMP register\n");
    }
    else
    {
        send_fmt(client, "\rNo active bits set in STATUS_TEMP register\n");
    }


    if (val & STATUS_BYTE_STATUS_CML_ERR)
    {
        send_fmt(client, "\rCML error detected\n");
    }
    else
    {
        send_fmt(client, "\rCML error not detected\n");
    }
#endif

    if (efuse->statusWord & STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK)
    {
        return printStatus(result, len, efuse);
    }
    return result;
}



void tps168_backend_io(I2c_device *i2c_device, SOCKET client, char *tokens[], int argc)
{
    if (argc < 4)
    {
        send_fmt(client, "ERR usage: i2c <bus_index> <device_index> <command> ...");
        return;
    }

    char *endptr;
    long addr;
    Efuse *efuse = i2c_device->device;

    if (strcmp(tokens[3], "dumpreg") == 0)
    {
        if (argc < 5)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> dumpreg <addr>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid addr: %s\n", tokens[4]);
            return;
        }

        switch (cmd_type(addr)) {
            case READ_BYTE:
            case READ_WRITE_BYTE:  
                send_fmt(client, "0x%x", getRegByteVal(addr, efuse));
                return;
            case READ_WORD:
            case READ_WRITE_WORD:
                send_fmt(client, "0x%x", getRegVal(true, addr, efuse));
                return;
            default:
                send_fmt(client, "ERR invalid cmd addr: %s\n", tokens[4]);
                return;
        }
    } else if (strcmp(tokens[3], "dumpregval") == 0)
    {
        if (argc < 5)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> dumpreg <addr>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid addr: %s\n", tokens[4]);
            return;
        }

        switch (cmd_type(addr)) {
            case READ_BYTE:
            case READ_WRITE_BYTE:  
                send_fmt(client, "%f", getDval(addr, getRegByteVal(addr, efuse)));
                return;
            case READ_WORD:
            case READ_WRITE_WORD:
                send_fmt(client, "%f", getDval(addr, getRegVal(true, addr, efuse)));
                return;
            default:
                send_fmt(client, "ERR invalid cmd addr: %s\n", tokens[4]);
                return;
        }
    } else if (strcmp(tokens[3], "setreg") == 0) {
        if (argc < 5)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> setreg <addr> (<val>)");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid addr: %s\n", tokens[4]);
            return;
        }

        long val = strtol(tokens[5], &endptr, 0);
        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid value for addr: addr=0x%lx, size=%ld",
                     addr, val);
            return;
        }
        switch (cmd_type(addr)) {
            case READ_BYTE:
            case READ_WORD:
                send_fmt(client, "ERR readonly reg: %x", addr);
                return;
            case READ_WRITE_BYTE:
                setRegByteVal((val & 0xFF), addr, efuse);
                send_fmt(client, "OK set addr 0x%x to val 0x%x", addr, val);
                break;
            case READ_WRITE_WORD:
                setRegValue(efuse, addr, (val & 0xFF), false);
                setRegValue(efuse, addr, ((val & 0xFF00) >> 8), true);
                send_fmt(client, "OK set addr 0x%x to val 0x%x", addr, val);
            case SEND_BYTE:
                break;
            default:
                send_fmt(client, "ERR invalid cmd addr: %s\n", tokens[4]);
                return;
        }
        proc_cmd(addr, i2c_device);
        return;
    } else if (strcmp(tokens[3], "setregval") == 0) {
        if (argc < 6)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> setreg <addr> <val>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid addr: %s\n", tokens[4]);
            return;
        }

        double val = strtod(tokens[5], &endptr);
        if (errno == ERANGE) {
            send_fmt(client, "ERR value out of range for addr: addr=0x%lx, size=%ld\n",
                     addr, val);
            return;
        }

        if (*endptr != '\0')
        {
            send_fmt(client, "ERR invalid value for addr: addr=0x%lx, size=%ld\n",
                     addr, val);
            return;
        }
        switch (cmd_type(addr)) {
            case READ_BYTE:
            case READ_WORD:
                send_fmt(client, "ERR readonly reg: %x", addr);
                return;
            case READ_WRITE_BYTE: 
            {
                uint16_t uVal = getUval(addr, val);
                setRegByteVal((uVal & 0xFF), addr, efuse);
                send_fmt(client, "OK set addr 0x%x to val 0x%x", addr, val);
                break;
            }
            case READ_WRITE_WORD:
            {
                uint16_t uVal = getUval(addr, val);
                setRegValue(efuse, addr, (uVal & 0xFF), false);
                setRegValue(efuse, addr, ((uVal & 0xFF00) >> 8), true);
                send_fmt(client, "OK set addr 0x%x to val 0x%x", addr, val);
            }
            default:
                send_fmt(client, "ERR invalid cmd addr: %s\n", tokens[4]);
                return;
        }
        proc_cmd(addr, i2c_device);
        return;
    } else if (strcmp(tokens[3], "dumpflt") == 0) {
        char * buf = printStatusLow(efuse);
        send_fmt(client, buf);
        free(buf);
        return;
    }
    send_fmt(client, "ERR usage: Unkown Cmd");
}

JNIEXPORT int JNICALL Java_Tps1689_i2cPort(JNIEnv *env, jobject obj, jint portIn)
{
    return createI2cPort(portIn);
}

/* Expectation is emulator is only started after CBs created ! no mutex!!*/
JNIEXPORT jint JNICALL Java_Tps1689_loadCb(JNIEnv *env, jobject thisObj, jint port_index)
{
    if (port_index < 0 || port_index >= I2C_NUM)
    {
        fprintf(stderr, "Invalid I2C port: %d\n", port_index);
        exit(1);
    }

    // get an empty index from the bus
    uint8_t index = i2c_bus_get_empty(&i2c_buses[port_index]);
    I2c_device * i2c_device = &i2c_buses[port_index].i2c_devices[index];
    i2c_device->device = malloc(sizeof(Efuse));
    i2c_device->i2c_io = tps1689_io;
    i2c_device->i2c_addr_match = tps1689_addr_match;
    i2c_device->i2c_signal = tps168_signal;
    i2c_device->backend_io = tps168_backend_io;
    

#ifndef IS_PROC
    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    i2c_device->jinstance = (*env)->NewGlobalRef(env, thisObj);
#endif

    tps168_init(i2c_device);
    callRstCfgCallback(i2c_device); // reset all registers
    printf("Loaded Cb!, index: %d\n", index);
    return index;
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_delCb(JNIEnv *env, jobject obj, jint port_index, jint index)
{
    del_i2c_device(env, port_index, index);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_updateCb(JNIEnv *env, jobject obj, jint port_index, jint index, jdouble Vin, jdouble Vout, jdouble VinCurr)
{
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->VinJava = Vin;
    efuse->VoutJava = Vout;
    efuse->VinCurrJava = VinCurr;
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_updateCbAddr(JNIEnv *env, jobject obj, jint port_index, jint index, jint addr)
{
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->addr = addr;
    printf("updated CbL index: %d, addr: %x\n", index, addr);
}

JNIEXPORT jboolean JNICALL Java_Tps1689_oVltWrn(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusWord |= (STATUS_WORD_INPUT_STATUS_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK); // latched
    efuse->statusIn |= STATUS_IN_VIN_OV_WARN_MSK;
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_IN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_oVltFlt(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusWord |= (STATUS_WORD_INPUT_STATUS_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK); // latched
    efuse->statusIn |= STATUS_IN_VIN_OV_FLT_MSK;
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_IN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_uVltFlt(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusWord |= (STATUS_BYTE_VIN_UV_FLT_MSK | STATUS_WORD_INPUT_STATUS_MSK); // latched
    efuse->statusIn |= STATUS_IN_VIN_UV_FLT_MSK;
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_IN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_uVltWrn(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusWord |= (STATUS_WORD_INPUT_STATUS_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK); // latched
    efuse->statusIn |= STATUS_IN_VIN_UV_WARN_MSK; // latched
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_IN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_uVltWrnOut(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusWord |= (STATUS_WORD_OUT_STATUS_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK); // latched
    efuse->statusOut |= STATUS_OUT_VOUT_UV_WARN_MSK; // latched

    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_OUT_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT void JNICALL Java_Tps1689_setOcDet(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusMfr2 |= STATUS_MFR_SPECIFIC_2_SC_FLT_MSK;
}

JNIEXPORT void JNICALL Java_Tps1689_setFetOn(JNIEnv *env, jobject obj, jint port_index, jint index, jboolean val) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    if (val == JNI_TRUE) {
        efuse->statusWord &= ~(STATUS_BYTE_FET_OFF_MSK);
    } else {
        efuse->statusWord |= STATUS_BYTE_FET_OFF_MSK;
    }

    // should none of the above be set?
}

JNIEXPORT jboolean JNICALL Java_Tps1689_setOcFlt(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusIn |= STATUS_IN_OC_FLT_MSK; // latched
    efuse->statusWord |= (STATUS_WORD_INPUT_STATUS_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK);

    if (!(efuse->fltMsk & FAULT_MASK_OC_FLT_MSK)) { // assert Fltb
        if ((efuse->smbaFltCfg & 0x1) || !(efuse->alrtMsk & ALERT_MASK_GLBL_FLT_MSK)) { // pin is Fltb or SMBA configured for gblflt
            return JNI_TRUE;
        }
    }
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_STATUS_IN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_setScFlt(JNIEnv *env, jobject obj, jint port_index, jint index) {
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    efuse->statusMfr2 |= STATUS_MFR_SPECIFIC_2_SC_FLT_MSK; // latched
    efuse->statusWord |= (STATUS_WORD_UNKNOWN_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK);

    if (!(efuse->fltMsk & FAULT_MASK_SC_FLT_MSK)) { // assert Fltb
        if ((efuse->smbaFltCfg & 0x1) || !(efuse->alrtMsk & ALERT_MASK_GLBL_FLT_MSK)) { // pin is Fltb or SMBA configured for gblflt
            return JNI_TRUE;
        }
    }

    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_UNKNOWN_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_pgAsrt(JNIEnv *env, jobject obj, jint port_index, jint index, jboolean asrt) { // live
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;
    if (asrt == JNI_TRUE) { // pgood asserted = 0
        efuse->statusWord &= ~STATUS_WORD_PGOODB_MSK;
        uint16_t val = efuse->statusWord;
        val &= ~STATUS_BYTE_VIN_UV_FLT_MSK;
        if (!val) {
            efuse->statusWord &= ~STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK;
        }
    } else { // pg deassert = pg low 
        efuse->statusMfr2 |= STATUS_MFR_SPECIFIC_2_PGOODB_MSK;
        efuse->statusWord |= (STATUS_WORD_PGOODB_MSK | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK | STATUS_WORD_UNKNOWN_MSK);
        if (!(efuse->smbaFltCfg & 0x1) && (!(efuse->alrtMsk & ALERT_MASK_UNKNOWN_MSK) || 
            !(efuse->alrtMsk & ALERT_MASK_PGOODB_MSK))) {
            return JNI_TRUE;
        }
    }
    return JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_Tps1689_swnDsrt(JNIEnv *env, jobject obj, jint port_index, jint index) { // live
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Efuse *efuse = (Efuse *)i2c_device->device;

    efuse->statusWord |= (STATUS_WORD_MFR_STATUS | STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK);
    efuse->statusMfr |= (STATUS_MFR_SPECIFIC_EXT_FLT_MSK);

    if (!(efuse->fltMsk & FAULT_MASK_EXT_FLT_MSK)) { // assert Fltb
        if ((efuse->smbaFltCfg & 0x1) || !(efuse->alrtMsk & ALERT_MASK_GLBL_FLT_MSK)) { // pin is Fltb or SMBA configured for gblflt
            return JNI_TRUE;
        }
    }
    if (!(efuse->smbaFltCfg & 0x1) && !(efuse->alrtMsk & ALERT_MASK_MFR_STATUS_MSK)) {
        return JNI_TRUE;
    }
    return JNI_FALSE;
}
