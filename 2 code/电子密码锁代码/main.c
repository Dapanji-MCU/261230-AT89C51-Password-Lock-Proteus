#include <reg51.h>
#include <intrins.h>

// --- Hardware Definitions (Keep these the same) ---
sbit LED_RED    = P1^0;
sbit LED_GREEN  = P1^1;
sbit LED_YELLOW = P1^2;
sbit BUZZER     = P1^3;

#define KEYPAD_PORT P2

// --- Global Variables ---
unsigned int ms_count = 0;

// Password storage in RAM (for modification)
unsigned char Password[4] = {'1', '2', '3', '4'};
unsigned char InputBuffer[4];   // User input
unsigned char TempBuffer[4];    // Temporary storage during password change
unsigned char InputCount = 0;   // Number of digits entered

// System States (Expanded for password modification)
enum {
    STATE_IDLE,         // 0: Waiting for input
    STATE_INPUT,        // 1: Receiving password
    STATE_CHECK,        // 2: Checking password
    STATE_SUCCESS,      // 3: Password correct
    STATE_FAIL,         // 4: Password incorrect
    STATE_MODIFY_1,     // 5: Enter new password (1st time)
    STATE_MODIFY_2,     // 6: Confirm new password (2nd time)
    STATE_MODIFY_SAVE   // 7: Save new password
};
unsigned char SysState = STATE_IDLE;

// Keyboard Map (Must be correct as previously tested)
unsigned char code Key_Map[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// Special key value for long press
#define KEY_STAR_SHORT  '*'
#define KEY_STAR_LONG   'L'

// --- Function Prototypes ---
void UART_Init(void);
void Timer0Init(void);
void Delay_ms(unsigned int ms);
void LED_Control(unsigned char led, unsigned char on);
void Buzzer_Control(unsigned char on);
void UART_SendByte(unsigned char dat);
void UART_SendString(unsigned char *str);
unsigned char Key_Scan(void);
bit CheckPassword(void);
void ClearInput(void);

// --- Main Function (Master Control) ---
void main(void) {
    unsigned char key;
    unsigned int led_timer = 0; // Independent timer for LED flashing
	
	Buzzer_Control(0);
	LED_Control(1,0);LED_Control(2,0);LED_Control(3,0);
    Timer0Init();
    UART_Init();
    Delay_ms(100);

    UART_SendString("Password Lock - Final Version Ready!\r\n");

    while(1) {
        key = Key_Scan(); // Scan the keypad continuously

        // --- 1. Key Press Handling ---
        if (key != 0) {
            Buzzer_Control(1); Delay_ms(50); Buzzer_Control(0); // Key press beep

            // Handle the '#' key to clear input regardless of state
            if (key == '#') {
                ClearInput();
                UART_SendString("\r\nInput Cleared.\r\n");
                continue; // Skip to next loop iteration
            }

            // Enter password change mode on long press of '*'
            if (key == KEY_STAR_LONG) {
                ClearInput();
                SysState = STATE_MODIFY_1;
                UART_SendString("\r\nEnter Password Change Mode.\r\n");
                UART_SendString("Please input new password: ");
                continue; // Skip to next loop iteration
            }

            // --- 2. State-Specific Key Handling ---
            switch(SysState) {
                case STATE_IDLE:
                case STATE_INPUT:
                    // Normal password entry
                    if (key >= '0' && key <= '9') {
                        if (InputCount < 4) {
                            SysState = STATE_INPUT; // Enter input state
                            InputBuffer[InputCount] = key;
                            InputCount++;
                            UART_SendByte('*'); // Mask password on serial
                        }
                    } else if (key == KEY_STAR_SHORT) {
                        // Check password if '*' is pressed
                        if (InputCount > 0) SysState = STATE_CHECK;
                    }
                    break;

                case STATE_MODIFY_1:
                    // First password entry for modification
                    if (key >= '0' && key <= '9') {
                        if (InputCount < 4) {
                            InputBuffer[InputCount] = key;
                            InputCount++;
                            UART_SendByte('*');
                        }
                    } else if (key == KEY_STAR_SHORT) {
                        if (InputCount == 4) { // Password must be 4 digits
                            unsigned char i;
                            for(i=0; i<4; i++) TempBuffer[i] = InputBuffer[i];
                            InputCount = 0;
                            SysState = STATE_MODIFY_2;
                            UART_SendString("\r\nPlease confirm new password: ");
                        }
                    }
                    break;

                case STATE_MODIFY_2:
                    // Second password entry for confirmation
                    if (key >= '0' && key <= '9') {
                        if (InputCount < 4) {
                            InputBuffer[InputCount] = key;
                            InputCount++;
                            UART_SendByte('*');
                        }
                    } else if (key == KEY_STAR_SHORT) {
                         if (InputCount == 4) SysState = STATE_MODIFY_SAVE;
                    }
                    break;
            }
        }

        // --- 3. State-Driven Actions ---
        switch(SysState) {
            case STATE_IDLE:
                // Do nothing, all LEDs off
                break;

            case STATE_INPUT:
                // Flash the red LED while receiving input
                if (ms_count - led_timer > 500) {
                    LED_RED = !LED_RED;
                    led_timer = ms_count;
                }
                break;

            case STATE_CHECK:
                // Check the password
                if (CheckPassword()) SysState = STATE_SUCCESS;
                else SysState = STATE_FAIL;
                break;

            case STATE_SUCCESS:
                // Password correct - show green LED for 2 seconds
                LED_Control(1, 0); LED_Control(2, 1);
                UART_SendString("\r\nPassword Correct!\r\n");
                Delay_ms(2000);
                ClearInput();
                break;

            case STATE_FAIL:
                // Password incorrect - show yellow LED and beep
                LED_Control(1, 0); LED_Control(3, 1);
                UART_SendString("\r\nPassword Incorrect!\r\n");
                for(key=0; key<5; key++) { Buzzer_Control(1); Delay_ms(80); Buzzer_Control(0); Delay_ms(80); }
                Delay_ms(1500);
                ClearInput();
                break;

            case STATE_MODIFY_1:
            case STATE_MODIFY_2:
                // Flash red and yellow LEDs alternately to prompt input
                if (ms_count - led_timer > 300) {
                    LED_RED = !LED_RED;
                    LED_YELLOW = !LED_YELLOW;
                    led_timer = ms_count;
                }
                break;

            case STATE_MODIFY_SAVE: {
                // Compare the two entered passwords
                unsigned char i, match = 1;
                for(i=0; i<4; i++) {
                    if(InputBuffer[i] != TempBuffer[i]) {
                        match = 0;
                        break;
                    }
                }

                if (match) {
                    // Passwords match - save the new password
                    for(i=0; i<4; i++) Password[i] = TempBuffer[i];
                    UART_SendString("\r\nPassword changed successfully!\r\n");
                    // Flash green LED to indicate success
                    LED_Control(2,0);
                    for(i=0; i<3; i++){ LED_Control(2,1); Delay_ms(150); LED_Control(2,0); Delay_ms(150); }
                } else {
                    // Passwords do not match
                    UART_SendString("\r\nPasswords do not match! Change failed.\r\n");
                    // Flash yellow LED to indicate failure
                    LED_Control(3,0);
                    for(i=0; i<3; i++){ LED_Control(3,1); Delay_ms(150); LED_Control(3,0); Delay_ms(150); }
                }
                ClearInput(); // Return to IDLE
                break;
              }
        }
    }
}

// --- Function Implementations ---

// Keypad Scan Function (Handles long press)
unsigned char Key_Scan(void) {
    unsigned char row, col, key_val = 0;
    unsigned int long_press_count = 0;

    KEYPAD_PORT = 0x0F;
    if ((KEYPAD_PORT & 0x0F) != 0x0F) {
        Delay_ms(10);
        if ((KEYPAD_PORT & 0x0F) != 0x0F) {
            for (row = 0; row < 4; row++) {
                KEYPAD_PORT = ~(0x10 << row);
                for (col = 0; col < 4; col++) {
                    if ((KEYPAD_PORT & (0x01 << col)) == 0) {
                        key_val = Key_Map[row][3-col]; // Use the correct column mapping
                        if (key_val == '*') {
                            // Long press detection for '*'
                            while((KEYPAD_PORT & (0x01 << col)) == 0) {
                                Delay_ms(10);
                                long_press_count++;
                                if (long_press_count > 150) { // ~1.5 seconds
                                    return KEY_STAR_LONG;
                                }
                            }
                            return KEY_STAR_SHORT;
                        } else {
                            // Wait for key release
                            while((KEYPAD_PORT & (0x01 << col)) == 0);
                            return key_val;
                        }
                    }
                }
            }
        }
    }
    return 0; // No key press
}

// Password Check Function
bit CheckPassword(void) {
    unsigned char i;
    if (InputCount != 4) return 0; // Must be 4 digits
    for(i=0; i<4; i++) {
        if(InputBuffer[i] != Password[i]) return 0;
    }
    return 1;
}

// Clear Input Buffer and Reset State
void ClearInput(void) {
    InputCount = 0;
    SysState = STATE_IDLE;
    LED_Control(1, 0);
    LED_Control(2, 0);
    LED_Control(3, 0);
}

// LED Control
void LED_Control(unsigned char led, unsigned char on) {
    switch(led) {
        case 1: LED_RED    = !on; break; // Common Anode: 0=ON, 1=OFF
        case 2: LED_GREEN  = !on; break;
        case 3: LED_YELLOW = !on; break;
    }
}

// --- Peripheral Initialization and Helper Functions (No Change) ---
void UART_Init(void) {
    SCON = 0x50; TMOD |= 0x20; PCON &= 0x7F;
    TH1 = 0xFD; TL1 = 0xFD; TR1 = 1; ES = 1; EA = 1;
}

void Timer0Init(void) {
    TMOD |= 0x01; TH0 = 0xFC; TL0 = 0x66;
    ET0 = 1; EA = 1; TR0 = 1;
}

void Delay_ms(unsigned int ms) {
    ms_count = 0; while(ms_count < ms);
}

void Buzzer_Control(unsigned char on) {
    BUZZER = on;
}

void UART_SendByte(unsigned char dat) {
    SBUF = dat; while(!TI); TI = 0;
}

void UART_SendString(unsigned char *str) {
    while(*str) { UART_SendByte(*str++); }
}

// --- Interrupt Routines (No Change) ---
void UART_ISR(void) interrupt 4 {
    if(RI) { RI = 0; } // We don't receive serial data in this project
}

void Timer0_ISR(void) interrupt 1 {
    TH0 = 0xFC; TL0 = 0x66;
    ms_count++;
    if(ms_count >= 60000) ms_count = 0; // Prevent overflow
}