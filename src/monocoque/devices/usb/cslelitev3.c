#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glob.h>

#include "cslelitev3.h"

#include "../../helper/confighelper.h"
#include "../../muta/include/muta.h"

const char* SYSFSRUMBLEPATH = "/sys/module/hid_fanatec/drivers/hid:f*/0003:0EB7:183B.*/rumble";


int cslelitev3_update(USBDevice* usbdevice, int effecttype, int play)
{

    int res = 0;
    int value = 0;

    if (play > 0)
    {
        switch (effecttype)
        {
            case (EFFECT_TYRESLIP):
                value = 0xff0000;
                break;
            case (EFFECT_TYRELOCK):
                value = 0xff00;
                break;
            case (EFFECT_ABSBRAKES):
                value = 0xffff00;
                break;
        }
    }

    fprintf(usbdevice->filehandle, "%i\n", value);
    fflush(usbdevice->filehandle);

    return res;
}

int cslelitev3_free(USBDevice* usbdevice)
{
    int res = 0;

    free(usbdevice->dev);

    fflush(usbdevice->filehandle);
    fclose(usbdevice->filehandle);

    return res;
}

int cslelitev3_init(USBDevice* usbdevice)
{
    mlogi("initializing CSL Elite V3 Pedals...");

    int res = 0;


    glob_t globlist;
    int i = 0;
    if (glob(SYSFSRUMBLEPATH, GLOB_PERIOD, NULL, &globlist) == GLOB_NOSPACE || glob(SYSFSRUMBLEPATH, GLOB_PERIOD, NULL, &globlist) == GLOB_NOMATCH)
    {
        res = 1;
    }
    if (glob(SYSFSRUMBLEPATH, GLOB_PERIOD, NULL, &globlist) == GLOB_ABORTED)
    {
        res = 2;
    }
    if (res == 0)
    {
        while (globlist.gl_pathv[i])
        {
            if (i == 0)
            {
                usbdevice->dev = strdup(globlist.gl_pathv[i]);
            }
            i++;
        }
    }
    globfree(&globlist);

    if (res == 1) {
        mloge("Could not find attach Club Sport Elite V3 Pedals");
        return res;
    }
    if (res == 2) {
        mloge("Permissions issue finding Club Sport Elite V3 Pedals");
        return res;
    }

    usbdevice->filehandle = fopen(usbdevice->dev, "w");

    if (!usbdevice->filehandle)
    {
        mloge("Could not open pedal device...");
        return res;
    }

    mlogd("CSL Elite V3 Pedals Successfully initialized...");

    return res;
}
