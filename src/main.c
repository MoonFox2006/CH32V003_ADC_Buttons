#include <ch32v00x.h>
#include "utils.h"
#include "buttons.h"

int main(void) {
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);

    STDOUT_Init(115200);
    BUTTONS_Init(ADC_Channel_2);

    STDOUT_puts("*** ADC buttons ***\r\n");

    while(1) {
        uint8_t btnState;

        if (BUTTONS_Read(&btnState)) {
            switch (btnState) {
#ifdef USE_PRESS_STATES
                case BTN_PRESS1:
                    STDOUT_puts("\r#1 pressed");
                    break;
                case BTN_LONGPRESS1:
                    STDOUT_puts("\r#1 long pressed");
                    break;
#endif
                case BTN_CLICK1:
                    STDOUT_puts("\r#1 clicked     \r\n");
                    break;
                case BTN_LONGCLICK1:
                    STDOUT_puts("\r#1 long clicked\r\n");
                    break;
#ifdef USE_PRESS_STATES
                case BTN_PRESS2:
                    STDOUT_puts("\r#2 pressed");
                    break;
                case BTN_LONGPRESS2:
                    STDOUT_puts("\r#2 long pressed");
                    break;
#endif
                case BTN_CLICK2:
                    STDOUT_puts("\r#2 clicked     \r\n");
                    break;
                case BTN_LONGCLICK2:
                    STDOUT_puts("\r#2 long clicked\r\n");
                    break;
#ifdef USE_PRESS_STATES
                case BTN_PRESS3:
                    STDOUT_puts("\r#3 pressed");
                    break;
                case BTN_LONGPRESS3:
                    STDOUT_puts("\r#3 long pressed");
                    break;
#endif
                case BTN_CLICK3:
                    STDOUT_puts("\r#3 clicked     \r\n");
                    break;
                case BTN_LONGCLICK3:
                    STDOUT_puts("\r#3 long clicked\r\n");
                    break;
#ifdef USE_PRESS_STATES
                case BTN_PRESS4:
                    STDOUT_puts("\r#4 pressed");
                    break;
                case BTN_LONGPRESS4:
                    STDOUT_puts("\r#4 long pressed");
                    break;
#endif
                case BTN_CLICK4:
                    STDOUT_puts("\r#4 clicked     \r\n");
                    break;
                case BTN_LONGCLICK4:
                    STDOUT_puts("\r#4 long clicked\r\n");
                    break;
            }
        }
    }
}
