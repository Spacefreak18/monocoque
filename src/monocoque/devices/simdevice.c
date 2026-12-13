#include <stdio.h>
#include <stdlib.h>

#include "simdevice.h"
#include "../helper/parameters.h"
#include "../helper/confighelper.h"
#include "../simulatorapi/simapi/simapi/simdata.h"
#include "../muta/include/muta.h"


int update(SimDevice* this, SimData* simdata)
{
    return ((vtable*)this->vtable)->update(this, simdata);
}

int simdevfree(SimDevice* this)
{
    return ((vtable*)this->vtable)->free(this);
}

int devupdate(SimDevice* this, SimData* simdata)
{

    return 0;
}

int devinit(SimDevice* simdevices, SimInfo* siminfo, int numdevices, DeviceSettings* ds, MonocoqueSettings* ms)
{
    mlogi("initializing simdevices for simapi %i...", siminfo->simulatorapi);
    int devices = 0;

    for (int j = 0; j < numdevices; j++)
    {
        simdevices[j].initialized = false;

        if (ds[j].dev_type == SIMDEV_USB) {
            USBDevice* sim = new_usb_device(&ds[j], ms, siminfo);
            if (sim != NULL)
            {
                simdevices[j] = sim->m;
                simdevices[j].initialized = true;
                simdevices[j].type = SIMDEV_USB;
                simdevices[j].fps = ds[j].fps;
                devices++;
            }
            else
            {
                mlogw("Could not initialize USB Device");
            }
        }

        if (ds[j].dev_type == SIMDEV_SOUND) {
            if(ms->disable_audio == true)
            {
                mlogi("skipping configured sound device due to disable_audio being specified...");
            }
            else
            {
                SoundDevice* sim = new_sound_device(&ds[j], ms, siminfo);
                if (sim != NULL)
                {

                    simdevices[j] = sim->m;
                    simdevices[j].initialized = true;
                    simdevices[j].type = SIMDEV_SOUND;
                    simdevices[j].fps = ds[j].fps;
                    devices++;
                }
                else
                {
                    mlogw("Could not initialize Sound Device");
                }
            }
        }

        if (ds[j].dev_type == SIMDEV_SERIAL) {

            SerialDevice* sim = new_serial_device(&ds[j], ms, siminfo);
            if (sim != NULL)
            {
                simdevices[j] = sim->m;
                simdevices[j].initialized = true;
                simdevices[j].type = SIMDEV_SERIAL;
                simdevices[j].fps = ds[j].fps;
                devices++;

            }
            else
            {
                mlogw("Could not initialize Serial Device");
            }
        }
    }

    return devices;
}
