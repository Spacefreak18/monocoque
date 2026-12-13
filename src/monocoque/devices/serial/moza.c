#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include <hidapi/hidapi.h>

#include "moza.h"
#include "../serialadapter.h"
#include "../../muta/include/muta.h"

#define MOZA_TIMEOUT 1000
#define MOZA_SERIAL_TEMPLATE {0x7e, 0x06, 0x41, 0x13, 0xfd, 0xde, 0x0, 0x0, 0x0, 0x0, 0x0}
#define MOZA_NUM_AVAILABLE_LEDS 10
#define MOZA_BLINKING_BIT 7
#define MOZA_PAYLOAD_SIZE 11
#define MOZA_MAGIC_VALUE 0x0d
#define BIT(nr) (1UL << (nr))

unsigned char moza_checksum(unsigned char *data, unsigned short size)
{
    unsigned int ret = MOZA_MAGIC_VALUE;
    for (unsigned short i = 0; i < size; i++)
    {
        ret += data[i];
    }

    return ret % 0x100;
}

int moza_update(SerialDevice* serialdevice, unsigned short rpm, unsigned short maxrpm)
{
    unsigned char bytes[] = MOZA_SERIAL_TEMPLATE;
    unsigned short size = MOZA_PAYLOAD_SIZE;
    float perctflt = ((float)rpm/(float)maxrpm)*100;
    int perct = round(perctflt);

    if (perct >= 10)
        bytes[9] |= BIT(0);

    if (perct >= 20)
        bytes[9] |= BIT(1);

    if (perct >= 30)
        bytes[9] |= BIT(2);

    if (perct >= 40)
        bytes[9] |= BIT(3);

    if (perct >= 50)
        bytes[9] |= BIT(4);

    if (perct >= 60)
        bytes[9] |= BIT(5);

    if (perct >= 70)
        bytes[9] |= BIT(6);

    if (perct >= 80)
        bytes[9] |= BIT(7);

    if (perct >= 90)
        bytes[8] |= BIT(0);

    if (perct >= 92)
        bytes[8] |= BIT(1);

    // blinking
    if (perct >= 94)
        bytes[8] |= BIT(MOZA_BLINKING_BIT);

    bytes[10] = moza_checksum(bytes, size);

    int result = 1;
    if (serialdevice->port)
    {
        mlogd("copying %i bytes to moza device", MOZA_PAYLOAD_SIZE);
        mlogt("writing bytes %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x from rpm %i maxrpm %i", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7], bytes[8], bytes[9], bytes[10], rpm, maxrpm);
        result = monocoque_serial_write(serialdevice->id, bytes, size, MOZA_TIMEOUT);
    }

    return result;
}

int moza_init(SerialDevice* serialdevice, const char* portdev)
{
    int id = monocoque_serial_open(serialdevice, portdev);
    if (id < 0) return id;
    serialdevice->id = id;
    return 0;
}
