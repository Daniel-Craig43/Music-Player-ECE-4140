/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
    CMD_NONE = 0,
    CMD_PLAY_PAUSE = 1,
    CMD_NEXT = 2,
    CMD_PREVIOUS = 3
} MusicCommand;

typedef struct
{
    int frequency;
    int duration;
    int pause;
} Note;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define OLED_I2C_ADDR  (0x3C << 1)
#define OLED_WIDTH     128
#define OLED_HEIGHT    64
#define OLED_PAGES     (OLED_HEIGHT / 8)

#define CLAP_THRESHOLD 2000

#define SONG_COUNT 6
#define REST 0

#define G3 196
#define GS3 208
#define A3 220
#define AS3 233
#define B3 247

#define C4 262
#define CS4 277
#define D4 294
#define DS4 311
#define E4 330
#define F4 349
#define FS4 370
#define G4 392
#define GS4 415
#define A4 440
#define AS4 466
#define B4 494

#define C5 523
#define CS5 554
#define D5 587
#define DS5 622
#define E5 659
#define F5 698
#define FS5 740
#define G5 784
#define GS5 831
#define A5 880
#define AS5 932
#define B5 988

#define C6 1047
#define CS6 1109
#define D6 1175

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim6;

/* USER CODE BEGIN PV */
static uint8_t encoderButtonLast = 1;
static uint32_t encoderButtonTime = 0;
static uint8_t encoderLastCLK = 1;
static uint32_t encoderLastTurnTime = 0;
static uint8_t oledBuffer[OLED_WIDTH * OLED_PAGES];

static int barCurrentNote = 0;
static int barTotalNotes = 0;
static uint8_t barActive = 0;

static const uint8_t font5x7[][5] = {
    [' ' - 32] = {0x00, 0x00, 0x00, 0x00, 0x00},
    ['-' - 32] = {0x08, 0x08, 0x08, 0x08, 0x08},
    ['.' - 32] = {0x00, 0x60, 0x60, 0x00, 0x00},
    ['>' - 32] = {0x41, 0x22, 0x14, 0x08, 0x00},
    ['0' - 32] = {0x3E, 0x51, 0x49, 0x45, 0x3E},
    ['1' - 32] = {0x00, 0x42, 0x7F, 0x40, 0x00},
    ['2' - 32] = {0x42, 0x61, 0x51, 0x49, 0x46},
    ['3' - 32] = {0x21, 0x41, 0x45, 0x4B, 0x31},
    ['4' - 32] = {0x18, 0x14, 0x12, 0x7F, 0x10},
    ['5' - 32] = {0x27, 0x45, 0x45, 0x45, 0x39},
    ['6' - 32] = {0x3C, 0x4A, 0x49, 0x49, 0x30},
    ['7' - 32] = {0x01, 0x71, 0x09, 0x05, 0x03},
    ['8' - 32] = {0x36, 0x49, 0x49, 0x49, 0x36},
    ['9' - 32] = {0x06, 0x49, 0x49, 0x29, 0x1E},
    ['A' - 32] = {0x7E, 0x11, 0x11, 0x11, 0x7E},
    ['B' - 32] = {0x7F, 0x49, 0x49, 0x49, 0x36},
    ['C' - 32] = {0x3E, 0x41, 0x41, 0x41, 0x22},
    ['D' - 32] = {0x7F, 0x41, 0x41, 0x22, 0x1C},
    ['E' - 32] = {0x7F, 0x49, 0x49, 0x49, 0x41},
    ['F' - 32] = {0x7F, 0x09, 0x09, 0x09, 0x01},
    ['G' - 32] = {0x3E, 0x41, 0x49, 0x49, 0x7A},
    ['H' - 32] = {0x7F, 0x08, 0x08, 0x08, 0x7F},
    ['I' - 32] = {0x00, 0x41, 0x7F, 0x41, 0x00},
    ['J' - 32] = {0x20, 0x40, 0x41, 0x3F, 0x01},
    ['K' - 32] = {0x7F, 0x08, 0x14, 0x22, 0x41},
    ['L' - 32] = {0x7F, 0x40, 0x40, 0x40, 0x40},
    ['M' - 32] = {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    ['N' - 32] = {0x7F, 0x04, 0x08, 0x10, 0x7F},
    ['O' - 32] = {0x3E, 0x41, 0x41, 0x41, 0x3E},
    ['P' - 32] = {0x7F, 0x09, 0x09, 0x09, 0x06},
    ['Q' - 32] = {0x3E, 0x41, 0x51, 0x21, 0x5E},
    ['R' - 32] = {0x7F, 0x09, 0x19, 0x29, 0x46},
    ['S' - 32] = {0x46, 0x49, 0x49, 0x49, 0x31},
    ['T' - 32] = {0x01, 0x01, 0x7F, 0x01, 0x01},
    ['U' - 32] = {0x3F, 0x40, 0x40, 0x40, 0x3F},
    ['V' - 32] = {0x1F, 0x20, 0x40, 0x20, 0x1F},
    ['W' - 32] = {0x3F, 0x40, 0x38, 0x40, 0x3F},
    ['X' - 32] = {0x63, 0x14, 0x08, 0x14, 0x63},
    ['Y' - 32] = {0x07, 0x08, 0x70, 0x08, 0x07},
    ['Z' - 32] = {0x61, 0x51, 0x49, 0x45, 0x43},
    ['a' - 32] = {0x20, 0x54, 0x54, 0x54, 0x78},
    ['b' - 32] = {0x7F, 0x48, 0x44, 0x44, 0x38},
    ['c' - 32] = {0x38, 0x44, 0x44, 0x44, 0x20},
    ['d' - 32] = {0x38, 0x44, 0x44, 0x48, 0x7F},
    ['e' - 32] = {0x38, 0x54, 0x54, 0x54, 0x18},
    ['f' - 32] = {0x08, 0x7E, 0x09, 0x01, 0x02},
    ['g' - 32] = {0x0C, 0x52, 0x52, 0x52, 0x3E},
    ['h' - 32] = {0x7F, 0x08, 0x04, 0x04, 0x78},
    ['i' - 32] = {0x00, 0x44, 0x7D, 0x40, 0x00},
    ['j' - 32] = {0x20, 0x40, 0x44, 0x3D, 0x00},
    ['k' - 32] = {0x7F, 0x10, 0x28, 0x44, 0x00},
    ['l' - 32] = {0x00, 0x41, 0x7F, 0x40, 0x00},
    ['m' - 32] = {0x7C, 0x04, 0x18, 0x04, 0x78},
    ['n' - 32] = {0x7C, 0x08, 0x04, 0x04, 0x78},
    ['o' - 32] = {0x38, 0x44, 0x44, 0x44, 0x38},
    ['p' - 32] = {0x7C, 0x14, 0x14, 0x14, 0x08},
    ['q' - 32] = {0x08, 0x14, 0x14, 0x18, 0x7C},
    ['r' - 32] = {0x7C, 0x08, 0x04, 0x04, 0x08},
    ['s' - 32] = {0x48, 0x54, 0x54, 0x54, 0x20},
    ['t' - 32] = {0x04, 0x3F, 0x44, 0x40, 0x20},
    ['u' - 32] = {0x3C, 0x40, 0x40, 0x20, 0x7C},
    ['v' - 32] = {0x1C, 0x20, 0x40, 0x20, 0x1C},
    ['w' - 32] = {0x3C, 0x40, 0x30, 0x40, 0x3C},
    ['x' - 32] = {0x44, 0x28, 0x10, 0x28, 0x44},
    ['y' - 32] = {0x0C, 0x50, 0x50, 0x50, 0x3C},
    ['z' - 32] = {0x44, 0x64, 0x54, 0x4C, 0x44},
};

volatile uint32_t mic_value = 0;
volatile uint32_t mic_min = 4095;
volatile uint32_t mic_max = 0;
volatile uint32_t mic_amplitude = 0;

volatile uint32_t clap_count = 0;
volatile uint32_t last_clap_time = 0;
volatile uint32_t clap_command = 0;
volatile uint8_t clap_active = 0;
uint32_t clap_active_time = 0;

uint16_t adc_buffer[400];
volatile uint8_t buffer_ready = 0;
volatile uint32_t dma_missed_buffers = 0;

uint8_t selectedSong = 0;
uint16_t currentNote = 0;

uint8_t musicPlaying = 0;
uint8_t musicPaused = 0;

uint32_t noteStartTime = 0;
uint32_t noteDuration = 0;
uint8_t noteInPause = 0;
uint32_t pausedTimeRemaining = 0;
uint8_t buttonWasPressed = 0;
uint8_t buttonLongHandled = 0;
uint32_t buttonPressTime = 0;
uint8_t buttonLastRaw = 0;
uint32_t buttonLastChangeTime = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void OLED_ShowPlaying(void);
void UpdateEncoder(void);
static void OLED_Command(uint8_t command);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Update(void);
void OLED_DrawPixel(int x, int y, uint8_t color);
void OLED_DrawChar(int x, int y, char c);
void OLED_DrawString(int x, int y, const char *str);
void OLED_ShowMenu(void);
void Set_buzzer_frequency(uint32_t frequency);
void UpdateMusic(void);
void StartSong(void);
void UpdateButton(void);
void HandleClapCommand(void);
void UpdateEncoderButton(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

Note imperialMelody[] = {
    {G4, 500, 80},
    {G4, 500, 80},
    {G4, 500, 80},
    {DS4, 350, 50},
    {AS4, 150, 50},
    {G4, 500, 80},
    {DS4, 350, 50},
    {AS4, 150, 50},
    {G4, 700, 200},

    {D5, 500, 80},
    {D5, 500, 80},
    {D5, 500, 80},
    {DS5, 350, 50},
    {AS4, 150, 50},
    {FS4, 500, 80},
    {DS4, 350, 50},
    {AS4, 150, 50},
    {G4, 700, 200}
};

Note marioMelody[] = {
    {E5, 150, 80},
    {E5, 150, 200},
    {E5, 150, 200},
    {C5, 150, 80},
    {E5, 150, 200},
    {G5, 300, 300},
    {G4, 300, 300},

    {C5, 200, 200},
    {G4, 200, 200},
    {E4, 200, 200},
    {A4, 150, 80},
    {B4, 150, 80},
    {AS4, 150, 80},
    {A4, 200, 200},

    {G4, 150, 80},
    {E5, 150, 80},
    {G5, 150, 80},
    {A5, 200, 200},
    {F5, 150, 80},
    {G5, 150, 200},
    {E5, 150, 80},
    {C5, 150, 80},
    {D5, 150, 80},
    {B4, 300, 200},

    {REST, 180, 0},
    {G5, 150, 80},
    {FS5, 150, 80},
    {F5, 150, 80},
    {DS5, 150, 80},
    {E5, 150, 200},

    {GS4, 150, 80},
    {A4, 150, 80},
    {C5, 150, 80},
    {A4, 150, 80},
    {C5, 150, 80},
    {D5, 200, 200},

    {G5, 150, 80},
    {FS5, 150, 80},
    {F5, 150, 80},
    {DS5, 150, 80},
    {E5, 150, 200},

    {C6, 150, 80},
    {C6, 150, 80},
    {C6, 150, 200},

    {G5, 150, 80},
    {FS5, 150, 80},
    {F5, 150, 80},
    {DS5, 150, 80},
    {E5, 150, 200},

    {GS4, 150, 80},
    {A4, 150, 80},
    {C5, 150, 80},
    {A4, 150, 80},
    {C5, 150, 80},
    {D5, 200, 200},

    {DS5, 200, 100},
    {D5, 200, 100},
    {C5, 500, 200}
};

Note jingleMelody[] = {
    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 600, 150},

    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 600, 150},

    {E4, 300, 80},
    {G4, 300, 80},
    {C4, 300, 80},
    {D4, 300, 80},
    {E4, 900, 200},

    {F4, 300, 80},
    {F4, 300, 80},
    {F4, 300, 80},
    {F4, 300, 80},

    {F4, 300, 80},
    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 300, 80},

    {E4, 300, 80},
    {D4, 300, 80},
    {D4, 300, 80},
    {E4, 300, 80},
    {D4, 600, 100},
    {G4, 600, 200},

    /* Second half */

    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 600, 150},

    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 600, 150},

    {E4, 300, 80},
    {G4, 300, 80},
    {C4, 300, 80},
    {D4, 300, 80},
    {E4, 900, 200},

    {F4, 300, 80},
    {F4, 300, 80},
    {F4, 300, 80},
    {F4, 300, 80},

    {F4, 300, 80},
    {E4, 300, 80},
    {E4, 300, 80},
    {E4, 300, 80},

    {G4, 300, 80},
    {G4, 300, 80},
    {F4, 300, 80},
    {D4, 300, 80},
    {C4, 900, 250}
};

Note hpMelody[] = {
    {B4, 300, 100},
    {E5, 450, 100},
    {G5, 150, 100},
    {FS5, 300, 100},
    {E5, 600, 150},

    {B5, 300, 100},
    {A5, 750, 150},
    {FS5, 750, 150},

    {E5, 450, 100},
    {G5, 150, 100},
    {FS5, 300, 100},
    {DS5, 600, 150},

    {F5, 300, 100},
    {B4, 900, 200},

    /* Extended section */

    {REST, 250, 0},
    {B4, 300, 100},
    {E5, 450, 100},
    {G5, 150, 100},
    {FS5, 300, 100},
    {E5, 600, 150},

    {B5, 300, 100},
    {D6, 600, 150},
    {CS6, 300, 100},
    {C6, 600, 150},

    {GS5, 300, 100},
    {C6, 450, 100},
    {B5, 150, 100},
    {AS5, 300, 100},
    {AS4, 600, 150},

    {G5, 300, 100},
    {E5, 900, 250},

    {G5, 300, 100},
    {B5, 600, 150},
    {G5, 300, 100},
    {B5, 600, 150},

    {G5, 300, 100},
    {C6, 600, 150},
    {B5, 300, 100},
    {AS5, 600, 150},

    {FS5, 300, 100},
    {G5, 450, 100},
    {B5, 150, 100},
    {AS5, 300, 100},
    {AS4, 600, 150},

    {B4, 300, 100},
    {B5, 900, 250},

    /* New closing sequence */

    {A5, 300, 100},
    {G5, 300, 100},
    {FS5, 300, 100},
    {E5, 450, 100},
    {B4, 900, 250}
};

Note nokiaMelody[] = {
    {E5, 200, 80},
    {D5, 200, 80},
    {FS4, 400, 100},
    {GS4, 400, 100},

    {CS5, 200, 80},
    {B4, 200, 80},
    {D4, 400, 100},
    {E4, 400, 100},

    {B4, 200, 80},
    {A4, 200, 80},
    {CS4, 400, 100},
    {E4, 400, 100},

    {A4, 700, 150}
};

Note samsungMelody[] = {
    {CS4, 300, 50},
    {FS4, 100, 50},
    {F4, 100, 50},
    {DS4, 100, 50},
    {CS4, 300, 50},
    {AS3, 300, 50},

    {B3, 100, 13},
    {CS4, 100, 13},
    {DS4, 100, 13},
    {GS3, 100, 13},
    {AS3, 100, 25},
    {B3, 100, 13},

    {AS3, 300, 50},
    {CS4, 300, 50},

    {CS4, 300, 50},
    {FS4, 100, 50},
    {F4, 100, 50},
    {DS4, 100, 50},
    {CS4, 300, 50},
    {FS4, 300, 50},

    {FS4, 100, 50},
    {GS4, 100, 50},
    {FS4, 100, 50},
    {F4, 100, 50},
    {DS4, 100, 50},
    {F4, 100, 50},
    {FS4, 400, 50}
};

Note *songs[SONG_COUNT] = {
    imperialMelody,
    marioMelody,
    jingleMelody,
    hpMelody,
    nokiaMelody,
    samsungMelody
};

uint16_t songLengths[SONG_COUNT] = {
    sizeof(imperialMelody) / sizeof(Note),
    sizeof(marioMelody) / sizeof(Note),
    sizeof(jingleMelody) / sizeof(Note),
    sizeof(hpMelody) / sizeof(Note),
    sizeof(nokiaMelody) / sizeof(Note),
    sizeof(samsungMelody) / sizeof(Note)
};

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM6_Init();
  MX_TIM1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);

  HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 400);
  HAL_TIM_Base_Start(&htim6);

  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  OLED_Init();
  OLED_ShowMenu();
  encoderLastCLK = HAL_GPIO_ReadPin(
      Encoder_CLK_GPIO_Port, Encoder_CLK_Pin);
  encoderButtonLast = HAL_GPIO_ReadPin(
      Encoder_SW_GPIO_Port, Encoder_SW_Pin);
  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED_GREEN);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  __disable_irq();
	  uint8_t ready = buffer_ready;
	  buffer_ready = 0;
	  __enable_irq();

	  if (ready == 3)
	  {
	      dma_missed_buffers++;
	      ready = 0;
	  }

	  if (ready != 0)
	  {
	      uint32_t overall_amplitude = 0;

	      for (uint32_t half = 0; half < 2; half++)
	      {
	          if ((ready & (1U << half)) == 0)
	              continue;

	          uint32_t start_index = half * 200;
	          uint32_t low = 4095;
	          uint32_t high = 0;

	          for (uint32_t i = start_index;
	               i < start_index + 200; i++)
	          {
	              uint32_t value = adc_buffer[i];

	              if (value < low)
	                  low = value;

	              if (value > high)
	                  high = value;
	          }

	          uint32_t amplitude = high - low;

	          if (amplitude > overall_amplitude)
	              overall_amplitude = amplitude;

	          mic_value = adc_buffer[start_index + 199];
	          mic_min = low;
	          mic_max = high;
	      }

	      mic_amplitude = overall_amplitude;
	  }

	  uint32_t current_time = HAL_GetTick();

	  if (ready != 0)
	  {
	      if (mic_amplitude > CLAP_THRESHOLD && clap_active == 0)
	      {
	          clap_active = 1;
	          clap_active_time = current_time;

	          if (clap_count == 0)
	          {
	              clap_count = 1;
	              last_clap_time = current_time;
	          }
	          else if ((current_time - last_clap_time) >= 150 &&
	                   (current_time - last_clap_time) <= 600)
	          {
	              clap_count++;
	              last_clap_time = current_time;
	          }
	      }

	      if (mic_amplitude < 1200 ||
	          (current_time - clap_active_time) >= 150)
	      {
	          clap_active = 0;
	      }
	  }

	  if (clap_count > 0 &&
	      (current_time - last_clap_time) > 600)
	  {
	      if (clap_count <= 3)
	      {
	          clap_command = clap_count;
	      }

	      clap_count = 0;
	  }

	  HandleClapCommand();
	  UpdateEncoder();
	  UpdateEncoderButton();
	  UpdateMusic();
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10D19CE4;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 79;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 9;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 999;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pins : USART_TX_Pin USART_RX_Pin */
  GPIO_InitStruct.Pin = USART_TX_Pin|USART_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : Encoder_SW_Pin */
  GPIO_InitStruct.Pin = Encoder_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(Encoder_SW_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Encoder_CLK_Pin Encoder_DT_Pin */
  GPIO_InitStruct.Pin = Encoder_CLK_Pin|Encoder_DT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void OLED_Init(void)
{
    HAL_Delay(100);

    OLED_Command(0xAE); // Display OFF
    OLED_Command(0xD5);
    OLED_Command(0x80);
    OLED_Command(0xA8);
    OLED_Command(0x3F);
    OLED_Command(0xD3);
    OLED_Command(0x00);
    OLED_Command(0x40);
    OLED_Command(0x8D);
    OLED_Command(0x14);
    OLED_Command(0x20);
    OLED_Command(0x02);
    OLED_Command(0xA1);
    OLED_Command(0xC8);
    OLED_Command(0xDA);
    OLED_Command(0x12);
    OLED_Command(0x81);
    OLED_Command(0x7F);
    OLED_Command(0xD9);
    OLED_Command(0xF1);
    OLED_Command(0xDB);
    OLED_Command(0x40);
    OLED_Command(0xA4);
    OLED_Command(0xA6);
    OLED_Command(0x2E);
    OLED_Command(0xAF); // Display ON

    OLED_Clear();
    OLED_Update();
}

static void OLED_Command(uint8_t command)
{
    uint8_t data[2] = {0x00, command};

    HAL_I2C_Master_Transmit(&hi2c1, OLED_I2C_ADDR,
                            data, 2, 100);
}

void OLED_Clear(void)
{
    for (int i = 0; i < OLED_WIDTH * OLED_PAGES; i++)
    {
        oledBuffer[i] = 0;
    }
}

void OLED_Update(void)
{
    uint8_t data[OLED_WIDTH + 1];

    data[0] = 0x40;

    for (int page = 0; page < OLED_PAGES; page++)
    {
        OLED_Command(0xB0 + page);
        OLED_Command(0x00);
        OLED_Command(0x10);

        for (int i = 0; i < OLED_WIDTH; i++)
        {
            data[i + 1] = oledBuffer[page * OLED_WIDTH + i];
        }

        HAL_I2C_Master_Transmit(&hi2c1, OLED_I2C_ADDR,
                                data, sizeof(data), 100);
    }
}

void OLED_DrawPixel(int x, int y, uint8_t color)
{
    if (x < 0 || x >= OLED_WIDTH ||
        y < 0 || y >= OLED_HEIGHT)
    {
        return;
    }

    uint16_t index = x + (y / 8) * OLED_WIDTH;
    uint8_t mask = 1U << (y % 8);

    if (color)
    {
        oledBuffer[index] |= mask;
    }
    else
    {
        oledBuffer[index] &= (uint8_t)~mask;
    }
}

void OLED_DrawChar(int x, int y, char c)
{
    if (c < 32 || c > 122)
        c = ' ';

    for (int col = 0; col < 5; col++)
    {
        uint8_t bits = font5x7[c - 32][col];

        for (int row = 0; row < 7; row++)
        {
            if (bits & (1U << row))
                OLED_DrawPixel(x + col, y + row, 1);
        }
    }
}

void OLED_ShowMenu(void)
{
    const char *songNames[SONG_COUNT] = {
        "Imperial March",
        "Mario",
        "Jingle Bells",
        "Harry Potter",
        "Nokia",
        "Samsung"
    };

    OLED_Clear();

    OLED_DrawString(10, 0, "SONG MENU");

    for (int i = 0; i < SONG_COUNT; i++)
    {
        int y = 12 + (i * 8);

        if (i == selectedSong)
        {
            OLED_DrawString(0, y, ">");
        }

        OLED_DrawString(10, y, songNames[i]);
    }

    OLED_Update();
}

void OLED_DrawString(int x, int y, const char *str)
{
    while (*str != '\0' && x + 5 < OLED_WIDTH)
    {
        OLED_DrawChar(x, y, *str);
        x += 6;
        str++;
    }
}

void UpdateEncoder(void)
{
    uint8_t clk = HAL_GPIO_ReadPin(
        Encoder_CLK_GPIO_Port, Encoder_CLK_Pin);

    uint8_t dt = HAL_GPIO_ReadPin(
        Encoder_DT_GPIO_Port, Encoder_DT_Pin);

    uint32_t now = HAL_GetTick();

    if (encoderLastCLK == 1 && clk == 0 && !musicPlaying)
    {
        if (now - encoderLastTurnTime >= 5)
        {
            if (dt == 1)
            {
                selectedSong =
                    (selectedSong + 1) % SONG_COUNT;
            }
            else
            {
                selectedSong =
                    (selectedSong + SONG_COUNT - 1)
                    % SONG_COUNT;
            }

            encoderLastTurnTime = now;
            OLED_ShowMenu();
        }
    }

    encoderLastCLK = clk;
}

void UpdateEncoderButton(void)
{
    uint8_t button = HAL_GPIO_ReadPin(
        Encoder_SW_GPIO_Port, Encoder_SW_Pin);

    uint32_t now = HAL_GetTick();

    if (encoderButtonLast == 1 && button == 0)
    {
        if (now - encoderButtonTime >= 200)
        {
            if (!musicPlaying)
            {
                StartSong();
            }

            encoderButtonTime = now;
        }
    }

    encoderButtonLast = button;
}

void OLED_ShowPlaying(void)
{
    const char *songNames[SONG_COUNT] = {
        "Imperial March",
        "Mario",
        "Jingle Bells",
        "Harry Potter",
        "Nokia",
        "Samsung"
    };

    OLED_Clear();

    OLED_DrawString(0, 0, "NOW PLAYING");
    OLED_DrawString(0, 16, songNames[selectedSong]);

    if (musicPaused)
        OLED_DrawString(0, 32, "PAUSED");
    else
        OLED_DrawString(0, 32, "PLAYING");

    if (barActive && barTotalNotes > 0)
    {
        int progress = (barCurrentNote * 120) / barTotalNotes;

        if (progress > 120)
            progress = 120;

        for (int x = 4; x < 124; x++)
        {
            OLED_DrawPixel(x, 52, 1);
            OLED_DrawPixel(x, 59, 1);
        }

        for (int y = 52; y <= 59; y++)
        {
            OLED_DrawPixel(4, y, 1);
            OLED_DrawPixel(123, y, 1);
        }

        for (int x = 5; x < 5 + progress && x < 123; x++)
        {
            for (int y = 54; y <= 57; y++)
                OLED_DrawPixel(x, y, 1);
        }
    }

    OLED_Update();
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        buffer_ready |= 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        buffer_ready |= 2;
    }
}

void Set_buzzer_frequency(uint32_t frequency)
{
    if (frequency == 0)
    {
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
        return;
    }

    uint32_t period = (1000000U / frequency) - 1U;

    __HAL_TIM_SET_AUTORELOAD(&htim1, period);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (period + 1U) / 2U);

    __HAL_TIM_SET_COUNTER(&htim1, 0);
}

void UpdateMusic(void)
{
    if (musicPlaying == 0 || musicPaused == 1)
    {
        return;
    }

    uint32_t currentTime = HAL_GetTick();

    if ((currentTime - noteStartTime) < noteDuration)
    {
        return;
    }

    if (noteInPause == 0)
    {
        Set_buzzer_frequency(0);

        noteInPause = 1;
        noteStartTime = currentTime;
        noteDuration = songs[selectedSong][currentNote].pause;
    }
    else
    {
        currentNote++;

        if (currentNote >= songLengths[selectedSong])
        {
            musicPlaying = 0;
            musicPaused = 0;
            noteInPause = 0;

            barActive = 0;
            barCurrentNote = 0;

            Set_buzzer_frequency(0);
            OLED_ShowMenu();

            return;
        }

        noteInPause = 0;
        noteStartTime = currentTime;
        noteDuration = songs[selectedSong][currentNote].duration;

        Set_buzzer_frequency(
            songs[selectedSong][currentNote].frequency
        );
        barCurrentNote = currentNote;
        OLED_ShowPlaying();
    }
}

void StartSong(void)
{
    currentNote = 0;

    musicPlaying = 1;
    musicPaused = 0;
    noteInPause = 0;

    barCurrentNote = 0;
    barTotalNotes = songLengths[selectedSong];
    barActive = 1;

    noteStartTime = HAL_GetTick();
    noteDuration = songs[selectedSong][currentNote].duration;

    Set_buzzer_frequency(
        songs[selectedSong][currentNote].frequency
    );

    OLED_ShowPlaying();
}

void UpdateButton(void)
{
    uint32_t now = HAL_GetTick();

    uint8_t pressed =
        (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET);

    // Detect a change in the raw button signal
    if (pressed != buttonLastRaw)
    {
        buttonLastChangeTime = now;
        buttonLastRaw = pressed;
    }

    // Accept the change only after 30 ms
    if ((now - buttonLastChangeTime) >= 30 &&
        pressed != buttonWasPressed)
    {
        buttonWasPressed = pressed;

        if (pressed)
        {
            buttonPressTime = now;
            buttonLongHandled = 0;
        }
        else
        {
            // Short press: select next song
            if (!buttonLongHandled && !musicPlaying)
            {
                selectedSong = (selectedSong + 1) % SONG_COUNT;
            }
        }
    }

    // Long press: start the selected song
    if (buttonWasPressed && !buttonLongHandled &&
        (now - buttonPressTime >= 1000))
    {
        buttonLongHandled = 1;
        StartSong();
    }
}

void HandleClapCommand(void)
{
    if (clap_command == CMD_NONE)
    {
        return;
    }

    uint32_t command = clap_command;
    clap_command = CMD_NONE;

    // Clap controls only work after playback starts
    if (musicPlaying == 0)
    {
        return;
    }

    if (command == CMD_PLAY_PAUSE)
    {
        if (musicPaused == 0)
        {
            uint32_t elapsed = HAL_GetTick() - noteStartTime;

            pausedTimeRemaining =
                (elapsed < noteDuration) ?
                (noteDuration - elapsed) : 0;

            musicPaused = 1;
            Set_buzzer_frequency(0);
        }
        else
        {
            musicPaused = 0;
            noteStartTime = HAL_GetTick();
            noteDuration = pausedTimeRemaining;

            if (noteInPause == 0)
            {
                Set_buzzer_frequency(
                    songs[selectedSong][currentNote].frequency
                );
            }
        }
        OLED_ShowPlaying();
    }
    else if (command == CMD_NEXT)
    {
        selectedSong = (selectedSong + 1) % SONG_COUNT;
        StartSong();
    }
    else if (command == CMD_PREVIOUS)
    {
        selectedSong = (selectedSong + SONG_COUNT - 1) % SONG_COUNT;
        StartSong();
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
