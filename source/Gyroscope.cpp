#include "Gyroscope.hpp"
#include "mcuhid.hpp"
extern "C" {
#include "gpio.h"
#include "i2c.h"
}

/*
 * Fake-gyro build for consoles with a dead gyroscope chip.
 *
 * The stock design waits for the gyro chip's "data ready" interrupt before it
 * writes a sample and signals the gyro events that games wait on. A dead chip
 * never raises that interrupt, so anything that waits for gyro data hangs.
 *
 * Here the gyro chip is never touched over I2C. A periodic 100 Hz timer
 * replaces the interrupt, and every sample is the console's own calibrated
 * zero point, so games see a gyro that works and is perfectly still.
 */

#define FAKE_GYRO_PERIOD_NS 10000000LL // 10 ms = 100 Hz, same rate as the real chip

void Gyroscope::DisableSampling() {
    m_internalstruct.sampling = 0;
    m_internalstruct.sleeping = 1;
    m_enabled = false;
}

void Gyroscope::SetSamplingRate(uint8_t samplingrate) {
    (void)samplingrate;
}

void Gyroscope::InternalSetup() {
    m_internalstruct.sleeping = 0;
}

void Gyroscope::SetupForSampling() {
    if (m_internalstruct.sampling)
        return;

    InternalSetup();
    m_internalstruct.sampling = 1;
}

void Gyroscope::EnableSampling() {
    m_enabled = true;
}

Result Gyroscope::InternalInit() {
    m_internalstruct.variant = 0;
    m_internalstruct.devid = 0;
    m_internalstruct.sleeping = 0;
    m_internalstruct.sampling = 1;
    DisableSampling();
    return 0;
}

void Gyroscope::ReadGyroData(GyroscopeEntry *entry) {
    // Raw values that convert to exactly zero motion with this console's calibration.
    // Sampling() turns raw (x, y, z) into (x, -z, y), and GetCalibParam() reports
    // zero points as (zeroX, -zeroZ, zeroY), so raw must be (zeroX, zeroY, zeroZ).
    entry->x = m_calibparam.zeroX;
    entry->y = m_calibparam.zeroY;
    entry->z = m_calibparam.zeroZ;
}

void Gyroscope::GetCalibParam(GyroscopeCalibrateParam *param) {
    param->zeroX = m_calibparam.zeroX;
    param->plusX = m_calibparam.plusX;
    param->minusX = m_calibparam.minusX;
    param->zeroY = -m_calibparam.zeroZ;
    param->plusY = m_calibparam.plusZ;
    param->minusY = m_calibparam.minusZ;
    param->zeroZ = m_calibparam.zeroY;
    param->plusZ = m_calibparam.plusY;
    param->minusZ = m_calibparam.minusY;
}

void Gyroscope::Initialize() {
    if (!m_initialized) {
        cfguInit();
        Result ret = CFG_GetConfigInfoBlk4(0x12, 0x40002u, &m_calibparam);

        if (R_FAILED(ret))
            *(u32*)0x127 = ret;

        InternalInit();

        // Periodic timer in place of the gyro chip's interrupt; the sampling thread waits on it.
        if (R_FAILED(svcCreateTimer(&m_intrevent, RESET_ONESHOT)))
            *(u32*)0x7 = 0x1233;

        if (R_FAILED(svcSetTimer(m_intrevent, FAKE_GYRO_PERIOD_NS, FAKE_GYRO_PERIOD_NS)))
            *(u32*)0x7 = 0x1235;

        for (int i = 0; i < 6; i++)
            if (R_FAILED(svcCreateEvent(&m_event[i], RESET_ONESHOT)))
                *(u32*)0x8 = 0x1234;

        m_initialized = 1;
    }
}

void Gyroscope::Sampling() {
    GyroscopeEntry rawvals;
    GyroscopeEntry fixedvals;
    ReadGyroData(&rawvals);
    fixedvals.x = rawvals.x;

    if (rawvals.z == -32768)
        rawvals.z = -32767;

    fixedvals.y = -rawvals.z;
    fixedvals.z = rawvals.y;

    m_ring->SetRaw(rawvals);
    m_ring->WriteToRing(fixedvals);

    for (int i = 0; i < 6; i++)
        svcSignalEvent(m_event[i]);
}
