#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <io/pad.h>
#include <sysutil/video.h>
#include <rsx/rsx.h>

#define MAX_BUFFERS 2

typedef struct {
    int height, width, id;
    uint32_t *ptr, offset;
} rsxBuffer;

gcmContextData *context;
rsxBuffer buffers[MAX_BUFFERS];
int currentBuffer = 0;

// متغيرات اللعبة
int gameState = 0; // 0 = القائمة الرئيسية، 1 = اللعب
int menuSelection = 0;
float playerX = 300.0f, playerY = 500.0f;
float velY = 0.0f;
int isJumping = 0;
int facingRight = 1;
int attackTimer = 0;
int weaponType = 0; // 0 = سيف، 1 = مسدس

// رسم مستطيل ملون على الشاشة
void drawRect(rsxBuffer *buf, int x, int y, int w, int h, uint32_t color) {
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= buf->height) continue;
        for (int i = x; i < x + w; i++) {
            if (i < 0 || i >= buf->width) continue;
            buf->ptr[j * buf->width + i] = color;
        }
    }
}

// رسم شخصية Stickman
void drawStickman(rsxBuffer *buf, int x, int y, int right, int attacking, int weapon) {
    uint32_t black = 0xFF111111;
    uint32_t red = 0xFFFF2222;
    uint32_t weaponColor = (weapon == 0) ? 0xFFCCCCCC : 0xFF333333;

    // الرأس
    drawRect(buf, x - 15, y - 90, 30, 30, black);
    // العين لتحديد الاتجاه
    drawRect(buf, right ? x + 5 : x - 12, y - 82, 7, 7, red);
    // الجسم
    drawRect(buf, x - 4, y - 60, 8, 45, black);
    // الأرجل
    drawRect(buf, x - 12, y - 15, 7, 35, black);
    drawRect(buf, x + 5, y - 15, 7, 35, black);
    // الذراع والسلاح
    int armX = right ? x + 4 : x - 28;
    drawRect(buf, armX, y - 50, 24, 6, black);

    if (weapon == 0) { // سيف
        int swordW = attacking ? 55 : 10;
        int swordH = attacking ? 8 : 45;
        int swordX = right ? (x + 25) : (x - 25 - swordW);
        int swordY = attacking ? (y - 52) : (y - 85);
        drawRect(buf, swordX, swordY, swordW, swordH, weaponColor);
    } else { // مسدس وطلقات
        int gunX = right ? (x + 25) : (x - 45);
        drawRect(buf, gunX, y - 53, 20, 10, weaponColor);
        if (attacking) {
            int bulletX = right ? (x + 50) : (x - 150);
            drawRect(buf, bulletX, y - 51, 100, 4, 0xFFFFDD00);
        }
    }
}

void initScreen() {
    void *host_addr = memalign(1024 * 1024, 64 * 1024 * 1024);
    context = rsxInit(0x10000, 64 * 1024 * 1024, host_addr);

    videoState state;
    videoGetState(0, 0, &state);
    videoResolution res;
    videoGetResolution(state.displayMode.resolution, &res);

    videoConfiguration vconfig;
    memset(&vconfig, 0, sizeof(videoConfiguration));
    vconfig.resolution = state.displayMode.resolution;
    vconfig.format = VIDEO_BUFFER_FORMAT_XRGB;
    vconfig.pitch = res.width * 4;
    videoConfigure(0, &vconfig, NULL, 0);

    for (int i = 0; i < MAX_BUFFERS; i++) {
        buffers[i].width = res.width;
        buffers[i].height = res.height;
        buffers[i].id = i;
        buffers[i].ptr = (uint32_t *)rsxMemalign(64, res.width * res.height * 4);
        rsxAddressToOffset(buffers[i].ptr, &buffers[i].offset);
        gcmSetDisplayBuffer(i, buffers[i].offset, res.width * 4, res.width, res.height);
    }
}

int main(int argc, char *argv[]) {
    initScreen();
    ioPadInit(7);
    padInfo padinfo;
    padData paddata;

    while (1) {
        ioPadGetInfo(&padinfo);
        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);

            if (gameState == 0) { // التحكم بالقائمة الرئيسية
                if (paddata.BTN_CROSS || paddata.BTN_START) {
                    weaponType = menuSelection;
                    gameState = 1;
                }
                if (paddata.BTN_DOWN) menuSelection = 1;
                if (paddata.BTN_UP) menuSelection = 0;
            } else { // التحكم داخل اللعب
                if (paddata.BTN_LEFT) { playerX -= 7.0f; facingRight = 0; }
                if (paddata.BTN_RIGHT) { playerX += 7.0f; facingRight = 1; }
                if (paddata.BTN_CROSS && !isJumping) { velY = -16.0f; isJumping = 1; }
                if (paddata.BTN_SQUARE && attackTimer == 0) { attackTimer = 12; }
                if (paddata.BTN_TRIANGLE) { weaponType = !weaponType; }
                if (paddata.BTN_SELECT) { gameState = 0; }
            }
        }

        rsxBuffer *buf = &buffers[currentBuffer];
        // خلفية السماء
        drawRect(buf, 0, 0, buf->width, buf->height, 0xFF87CEEB);

        if (gameState == 0) {
            // تصميم القائمة الرئيسية
            drawRect(buf, buf->width/2 - 200, 150, 400, 350, 0xFF222222);
            // خيار 1: سيف (أحمر عند التحديد)
            drawRect(buf, buf->width/2 - 150, 220, 300, 60, menuSelection == 0 ? 0xFFE63946 : 0xFF555555);
            // خيار 2: مسدس (أحمر عند التحديد)
            drawRect(buf, buf->width/2 - 150, 320, 300, 60, menuSelection == 1 ? 0xFFE63946 : 0xFF555555);
        } else {
            // فيزياء الجاذبية والأرضية
            playerY += velY;
            velY += 0.8f;
            if (playerY >= buf->height - 120) {
                playerY = buf->height - 120;
                velY = 0;
                isJumping = 0;
            }
            if (attackTimer > 0) attackTimer--;

            // رسم الخريطة (الأرضية والمنصات)
            drawRect(buf, 0, buf->height - 100, buf->width, 100, 0xFF2E7D32);
            drawRect(buf, 500, buf->height - 240, 250, 25, 0xFF5D4037);

            // رسم اللاعب
            drawStickman(buf, (int)playerX, (int)playerY, facingRight, attackTimer > 0, weaponType);
        }

        gcmSetFlip(context, currentBuffer);
        rsxFlushBuffer(context);
        gcmSetWaitFlip(context);
        currentBuffer = !currentBuffer;
    }
    return 0;
}

