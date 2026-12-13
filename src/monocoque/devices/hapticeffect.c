#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <math.h>

#include "usbhapticdevice.h"
#include "simdevice.h"
#include "../../helper/confighelper.h"
#include "../../simulatorapi/simapi/simapi/simdata.h"
#include "../../simulatorapi/simapi/simapi/simmapper.h"
#include "../../muta/include/muta.h"

#define kmhtoms      0.277778
#define minspeedinms 0.5
#define minvelocity  50
#define maxbrake     0
#define maxthrottle  0
#define maxXvelocity 0.001
#define minYvelocity 0
#define maxZvelocity 1


bool hasTyreDiameter(SimData* simdata)
{
    if (simdata->tyrediameter[0] <= 0 || simdata->tyrediameter[1] <= 0 || simdata->tyrediameter[2] <= 0 || simdata->tyrediameter[3] <= 0)
    {
        mlogt("failed to find tyre diameter data");
        return false;
    }
    mlogt("tyre diameter data found");
    return true;
}

int loadtyreconfig(SimData* simdata, char* configfile, bool setDiameters)
{
    config_t cfg;
    config_init(&cfg);
    const config_setting_t* config_cars = NULL;

    if (!config_read_file(&cfg, configfile))
    {
        mlogw("Could not open diameters save file.");
        config_destroy(&cfg);
        return 1;
    }

    config_cars = config_lookup(&cfg, "cars");

    if(config_cars == NULL)
    {
        mlogd("diameters config file corrupted");
        config_destroy(&cfg);
        return 1;
    }
    mlogt("parsing diameters config file");

    const int cars = config_setting_length(config_cars);

    bool foundCar = false;
    int i = 0;
    while (i<cars)
    {
        DeviceSettings settings;

        config_setting_t* config_car = config_setting_get_elem(config_cars, i);
        if(config_car != NULL)
        {
            const char* car;
            const char* simstr;
            int sim = 0;
            double tyre0;
            double tyre1;
            double tyre2;
            double tyre3;
            config_setting_lookup_string(config_car, "car", &car);
            config_setting_lookup_float(config_car, "tyre0", &tyre0);
            config_setting_lookup_float(config_car, "tyre1", &tyre1);
            config_setting_lookup_float(config_car, "tyre2", &tyre2);
            config_setting_lookup_float(config_car, "tyre3", &tyre3);
            int found = config_setting_lookup_int(config_car, "sim", &sim);
            //if(found == CONFIG_FALSE)
            //{
            //    int found = config_setting_lookup_int(config_car, "sim", &sim);
            //}
            //else
            //{
            //    sim = simapi_strtogame(simstr);
            //}


            if(simdata->car != NULL && car != NULL)
            {
                if(simdata->car[0] != '\0' && car[0] != '\0')
                {
                    mlogt("%s %s %i %i", simdata->car, car, simdata->simexe, sim);
                    if (strcicmp(car, simdata->car) == 0 && sim == simdata->simexe)
                    {
                        mlogi("found saved car %s with tyre diameters %f %f %f %f", car, tyre0, tyre1, tyre2, tyre3);
                        foundCar = true;
                        if(setDiameters == true)
                        {
                            simdata->tyrediameter[0] = tyre0;
                            simdata->tyrediameter[1] = tyre1;
                            simdata->tyrediameter[2] = tyre2;
                            simdata->tyrediameter[3] = tyre3;

                        }
                        break;
                    }
                }
            }
        }
        else
        {
            mlogw("Possible corruption in config file on entry %i attempting to continue", i+1);
        }
        i++;
    }


    config_destroy(&cfg);

    if(foundCar == true)
    {
        return i;
    }
    return -1;
}

int savetyreconfig(SimData* simdata, char* configfile)
{
    config_t cfg;
    config_setting_t* root;
    config_setting_t* array;
    config_setting_t* carobject;
    config_setting_t* setting;


    config_init(&cfg);
    if (!config_read_file(&cfg, configfile))
    {
        mlogw("Could not open diameters save file, creating new.");
        root = config_root_setting(&cfg);
        array = config_setting_add(root, "cars", CONFIG_TYPE_LIST);
    }
    else
    {
        array = config_lookup(&cfg, "cars");
    }

    // TODO add check to not add same car-sim combination twice
    carobject = config_setting_add(array, "cars", CONFIG_TYPE_GROUP);

    setting = config_setting_add(carobject, "car", CONFIG_TYPE_STRING);
    config_setting_set_string(setting, simdata->car);
    setting = config_setting_add(carobject, "sim", CONFIG_TYPE_INT64);
    config_setting_set_int64(setting, simdata->simexe);
    setting = config_setting_add(carobject, "tyre0", CONFIG_TYPE_FLOAT);
    config_setting_set_float(setting, simdata->tyrediameter[0]);
    setting = config_setting_add(carobject, "tyre1", CONFIG_TYPE_FLOAT);
    config_setting_set_float(setting, simdata->tyrediameter[1]);
    setting = config_setting_add(carobject, "tyre2", CONFIG_TYPE_FLOAT);
    config_setting_set_float(setting, simdata->tyrediameter[2]);
    setting = config_setting_add(carobject, "tyre3", CONFIG_TYPE_FLOAT);
    config_setting_set_float(setting, simdata->tyrediameter[3]);

    /* Write out the new configuration. */
    if(! config_write_file(&cfg, configfile))
    {
      mlogi("Error while writing file.");
      config_destroy(&cfg);
    }

    mlogi("New configuration successfully written to: %s for sim %i, car %s\n", configfile, simdata->simexe, simdata->car);

    config_destroy(&cfg);

    return 0;
}

void getTyreDiameter(SimData* simdata)
{
    if(simdata->velocity > minvelocity && simdata->brake <= maxbrake && simdata->gas <= maxthrottle)
    {
        double Speedms = kmhtoms * simdata->velocity;
        if (simdata->Xvelocity/Speedms < maxXvelocity)
        {
            for(int i = 0; i < 4; i++)
            {
                simdata->tyrediameter[i] = Speedms / simdata->tyreRPS[i] * 2;
            }
            mlogi("Successfully set tyre diameters for wheel slip effects.");
        }

    }
}

int initializeHapticEffect(HapticEffect* h, HapticEffectSettings* hs, MonocoqueSettings* ms)
{

    switch (hs->effect_type)
    {
        case (EFFECT_ENGINERPM):
            h->effecttype = EFFECT_ENGINERPM;
            mlogi("Initializing haptic effect for engine vibrations.");
            break;
        case (EFFECT_GEARSHIFT):
            h->effecttype = EFFECT_GEARSHIFT;
            mlogi("Initializing haptic effect for gear shift vibrations.");
            break;
        case (EFFECT_TYRESLIP):
            h->effecttype = EFFECT_TYRESLIP;
            mlogi("Initializing haptic effect for tyre slip vibrations.");
            break;
        case (EFFECT_TYRELOCK):
            h->effecttype = EFFECT_TYRELOCK;
            mlogi("Initializing haptic effect for tyre lock vibrations.");
            break;
        case (EFFECT_ABSBRAKES):
            h->effecttype = EFFECT_ABSBRAKES;
            mlogi("Initializing haptic effect for abs vibrations.");
            break;
    
        case (EFFECT_SUSPENSION):
            h->effecttype = EFFECT_SUSPENSION;
            mlogi("Initializing haptic effect for suspension vibrations.");
            break;
    }

    h->tyre = hs->tyre;
    mlogi("Haptic effect: %i %i, tyre %i %i", h->effecttype, hs->effect_type, h->tyre, hs->tyre);

    h->threshold = hs->threshold;
    h->modulationType = hs->modulation;
    h->basefrequency = hs->frequency;
    h->frequencyMax = hs->frequencyMax;
    h->baseamplitude = hs->amplitude;
    h->amplitudeMax = hs->amplitudeMax;
    h->motorposition = hs->motorposition;
    h->duration = hs->duration;

    mlogt("haptic duration: %f", h->duration);
    mlogt("haptic base frequency: %i", h->basefrequency);
    mlogt("haptic base amplitude: %i", h->baseamplitude);
    mlogt("haptic motorposition: %i", h->motorposition);

    return 0;
}


double slipeffect(SimData* simdata, HapticEffect* h)
{
    int effecttype = h->effecttype;
    int tyre = h->tyre;
    double threshold = h->threshold;
    double play = 0;
    double wheelslip[4];
    wheelslip[0] = 0;
    wheelslip[1] = 0;
    wheelslip[2] = 0;
    wheelslip[3] = 0;

    int sim_slip_ratio = 0;
    for (int i = 0; i < 4; i++)
    {
        if (fabs(simdata->tyreslipratio[i]) != 0.0)
        {
            sim_slip_ratio = 1;
            break;
        }
    }

    if(sim_slip_ratio == 0)
    {
        //mlogt("wheel vibration calculation with wheel config set to %i configchecked %i configfile %s car %s sim %i", useconfig, *configcheck, configfile, simdata->car, simdata->simexe);

        switch (effecttype)
        {
            case (EFFECT_TYRESLIP):
            case (EFFECT_TYRELOCK):
            case (EFFECT_ABSBRAKES):


                if(hasTyreDiameter(simdata)==true)
                {
                    double Speedms = kmhtoms * simdata->velocity;
                    mlogt("attempting wheel slip calculation");
                    if (Speedms > minspeedinms)
                    {
                        for(int i = 0; i < 4; i++)
                        {
                            wheelslip[i] = (Speedms - simdata->tyrediameter[i] * simdata->tyreRPS[i] / 2) / Speedms;
                        }
                    }
                    else
                    {
                        for(int i = 0; i < 4; i++)
                        {
                            wheelslip[i] = 0;
                        }
                    }
                    mlogt("wheelslip values are %f %f %f %f", wheelslip[0], wheelslip[1], wheelslip[2], wheelslip[3]);
                    mlogt("velocities (x,y,z) are %f %f %f", simdata->Xvelocity, simdata->Yvelocity, simdata->Zvelocity);
                }
                break;
            case EFFECT_SUSPENSION:
                break;
            default:
                mlogw("Unknown effect type %i", effecttype);
        }
    }
    else
    {
        for (int i = 0; i < 4; i++)
        {
            wheelslip[i] = simdata->tyreslipratio[i];
        }
        mlogt("wheelslip values from sim are %f %f %f %f", wheelslip[0], wheelslip[1], wheelslip[2], wheelslip[3]);
    }

    if(simdata->Yvelocity <= minYvelocity)
    {
        return 0;
    }
    if(fabs(simdata->Zvelocity) > maxZvelocity)
    {
        return 0;
    }


    switch (effecttype)
    {
        case (EFFECT_TYRESLIP):

            if (tyre == FRONTLEFT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[0] < -threshold)
                {
                    play += fabs(wheelslip[0]) - fabs(threshold);
                    mlogt("slip is %f", play);
                }
            }
            if (tyre == FRONTRIGHT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[1] < -threshold)
                {
                    play += fabs(wheelslip[1]) - fabs(threshold);
                    mlogt("slip is %f", play);
                }
            }
            if (tyre == REARLEFT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[2] < -threshold)
                {
                    play += fabs(wheelslip[2]) - fabs(threshold);
                    mlogt("slip is %f", play);
                }
            }
            if (tyre == REARRIGHT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[3] < -threshold)
                {
                    play += fabs(wheelslip[3]) - fabs(threshold);
                    mlogt("slip is %f", play);
                }
            }
            break;

        case (EFFECT_TYRELOCK):
            if (tyre == FRONTLEFT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[0] > threshold)
                {
                    play += wheelslip[0] - threshold;
                    mlogt("lock is %f", play);
                }
            }
            if (tyre == FRONTRIGHT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[1] > threshold)
                {
                    play += wheelslip[1] - threshold;
                    mlogt("lock is %f", play);
                }
            }
            if (tyre == REARLEFT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[2] > threshold)
                {
                    play += wheelslip[2] - threshold;
                    mlogt("lock is %f", play);
                }
            }
            if (tyre == REARRIGHT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[3] > threshold)
                {
                    play += wheelslip[3] - threshold;
                    mlogt("lock is %f", play);
                }
            }

            break;
        case (EFFECT_ABSBRAKES):
            threshold = simdata->abs + threshold;
            if (tyre == FRONTLEFT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[0] > threshold)
                {
                    play += wheelslip[0] - threshold;
                    mlogt("abs is %f", play);
                }
            }
            if (tyre == FRONTRIGHT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(wheelslip[1] > threshold)
                {
                    play += wheelslip[1] - threshold;
                    mlogt("abs is %f", play);
                }
            }
            if (tyre == REARLEFT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[2] > threshold)
                {
                    play += wheelslip[2] - threshold;
                    mlogt("abs is %f", play);
                }
            }
            if (tyre == REARRIGHT || tyre == REARS || tyre == ALLFOUR)
            {
                if(wheelslip[3] > threshold)
                {
                    play += wheelslip[3] - threshold;
                    mlogt("abs is %f", play);
                }
            }
            if(simdata->abs <= 0)
            {
                play = 0;
            }
            break;

        case (EFFECT_SUSPENSION):

            if (tyre == FRONTLEFT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(simdata->suspension[0] > threshold)
                {
                    play += simdata->suspension[0] - threshold;
                    mlogt("suspension is %f", play);
                }
            }
            if (tyre == FRONTRIGHT || tyre == FRONTS || tyre == ALLFOUR)
            {
                if(simdata->suspension[1] > threshold)
                {
                    play += simdata->suspension[1] - threshold;
                    mlogt("suspension is %f", play);
                }
            }
            if (tyre == REARLEFT || tyre == REARS || tyre == ALLFOUR)
            {
                if(simdata->suspension[2] > threshold)
                {
                    play += simdata->suspension[2] - threshold;
                    mlogt("suspension is %f", play);
                }
            }
            if (tyre == REARRIGHT || tyre == REARS || tyre == ALLFOUR)
            {
                if(simdata->suspension[3] > threshold)
                {
                    play += simdata->suspension[3] - threshold;
                    mlogt("suspension is %f", play);
                }
            }
            break;
    }

    return play;
}

