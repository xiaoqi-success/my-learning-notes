#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <gpiod.h>

#define CHIP_NAME   "gpiochip4"
#define KEY_OFFSET  1
#define LED_OFFSET  3
#define DEBOUNCE_MS 20
#define POLL_INTERVAL_MS 10

static struct gpiod_chip *g_chip = NULL;
static struct gpiod_line *g_key_line = NULL;
static struct gpiod_line *g_led_line = NULL;

static void release(void)
{
    if (g_key_line) gpiod_line_release(g_key_line);
    if (g_led_line) gpiod_line_release(g_led_line);
    if (g_chip) gpiod_chip_close(g_chip);
    printf("\n资源释放完成\n");
}

static void sigint_handler(int sig)
{
    (void)sig;
    release();
    exit(0);
}

int main(void)
{
    signal(SIGINT, sigint_handler);
    int led_state = 0;
    int last_key_val = 1; // 空闲时高电平

    g_chip = gpiod_chip_open_by_name(CHIP_NAME);
    g_key_line = gpiod_chip_get_line(g_chip, KEY_OFFSET);
    g_led_line = gpiod_chip_get_line(g_chip, LED_OFFSET);

    // 按键：普通输入，不注册边沿事件
    gpiod_line_request_input(g_key_line, "key_poll");
    // LED：输出，初始熄灭（高电平）
    gpiod_line_request_output(g_led_line, "led_poll", 1);

    printf("轮询版本启动，Ctrl+C 退出\n");

    while (1)
    {
        int val = gpiod_line_get_value(g_key_line);

        // 检测：之前是高，现在变低 → 疑似按下
        if (last_key_val == 1 && val == 0)
        {
            usleep(DEBOUNCE_MS * 1000);
            val = gpiod_line_get_value(g_key_line);
            if (val == 0)
            {
                led_state = !led_state;
                if (led_state)
                    gpiod_line_set_value(g_led_line, 0);
                else
                    gpiod_line_set_value(g_led_line, 1);
                printf("按键按下，翻转LED\n");
            }
        }
        last_key_val = val;
        usleep(POLL_INTERVAL_MS * 1000);
    }

    release();
    return 0;
}
