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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TIEMPO_INICIAL_SEG 5999
#define RX_BUFFER_SIZE 64
#define T_REBOTE_MS 20
#define MAX_HISTORIAL 15
#define TAM_MAX_CMD   32

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim8;
DMA_HandleTypeDef hdma_tim8_up;

UART_HandleTypeDef huart4;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
		.name = "defaultTask",
		.stack_size = 128 * 4,
		.priority = (osPriority_t) osPriorityNormal,
};
/* USER CODE BEGIN PV */
const osThreadAttr_t HighPriorityTask_attributes = {
		.name = "highTask",
		.stack_size = 128 * 4,
		.priority = (osPriority_t) osPriorityHigh,
};


const uint8_t patrones[10] = {
		0x3F, // 0: a, b, c, d, e, f
		0x06, // 1: b, c
		0x5B, // 2: a, b, d, e, g
		0x4F, // 3: a, b, c, d, g
		0x66, // 4: b, c, f, g
		0x6D, // 5: a, c, d, f, g
		0x7D, // 6: a, c, d, e, f, g
		0x07, // 7: a, b, c
		0x7F, // 8: a, b, c, d, e, f, g
		0x6F  // 9: a, b, c, d, f, g
};
volatile uint32_t ticks_1s = 0;
volatile uint8_t display_buffer[4] = {0, 0, 0, 0};
volatile bool crono_activo = false;
uint8_t rx_byte = 0;                          // Byte entrante actual
char rx_buffer[RX_BUFFER_SIZE];               // Búfer acumulador
volatile uint8_t rx_index = 0;                // Posición actual dentro del búfer
volatile bool cadena_recibida = false;
uint32_t segundos_totales = TIEMPO_INICIAL_SEG;
uint32_t ticks_locales = 0;
GPIO_PinState estado_sw1 = GPIO_PIN_SET;
GPIO_PinState estado_sw2 = GPIO_PIN_SET;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM1_Init(void);
static void MX_UART4_Init(void);
static void MX_TIM8_Init(void);
static void MX_TIM2_Init(void);
void StartDefaultTask(void *argument);

/* USER CODE BEGIN PFP */
void TogglePinOsDelay(void *argument);
void TogglePinOsDelayUntil(void *argument);
void t2(void *argument);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance == UART4) {
		if (rx_byte == '\n' || rx_byte == '\r') {
			if (rx_index > 0) {
				rx_buffer[rx_index] = '\0';   // Cerrar el string con terminador nulo
				cadena_recibida = true;
				rx_index = 0;                 // Reiniciar el índice para el próximo mensaje
			}
		}
		else {
			// Guardar el carácter si hay espacio disponible
			if (rx_index < RX_BUFFER_SIZE - 1) {
				rx_buffer[rx_index++] = (char)rx_byte;
			} else {
				// Protección contra desbordamiento de búfer
				rx_index = 0;
			}
		}

		// Re-armar siempre la interrupción para esperar el siguiente byte
		HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
	}
}


void Display_LimpiarPatron(void) {
	segundos_totales = TIEMPO_INICIAL_SEG;
	ticks_1s = 0;
	ticks_locales = 0;

	uint8_t r_min = segundos_totales / 60;
	uint8_t r_seg = segundos_totales % 60;
	display_buffer[0] = r_seg % 10;
	display_buffer[1] = r_seg / 10;
	display_buffer[2] = r_min % 10;
	display_buffer[3] = r_min / 10;
}

void Display_CargarTiempo(uint32_t seg_totales) {
	uint8_t minutos  = seg_totales / 60;
	uint8_t segundos = seg_totales % 60;

	display_buffer[0] = segundos % 10; // Segundos unidad  (D0)
	display_buffer[1] = segundos / 10; // Segundos decena  (D1)
	display_buffer[2] = minutos % 10;  // Minutos unidad   (D2)
	display_buffer[3] = minutos / 10;  // Minutos decena   (D3)
}

void Display_EscribirPatron(uint8_t patron) {
	HAL_GPIO_WritePin(SEGA_GPIO_Port,  SEGA_Pin,  (patron & (1 << 0)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGB_GPIO_Port,  SEGB_Pin,  (patron & (1 << 1)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGC_GPIO_Port,  SEGC_Pin,  (patron & (1 << 2)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGD_GPIO_Port,  SEGD_Pin,  (patron & (1 << 3)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGE_GPIO_Port,  SEGE_Pin,  (patron & (1 << 4)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGF_GPIO_Port,  SEGF_Pin,  (patron & (1 << 5)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SEGG_GPIO_Port,  SEGG_Pin,  (patron & (1 << 6)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(DEC_GPIO_Port, DEC_Pin, (patron & (1 << 7)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Display_SeleccionarDigito(uint8_t digito) {
	/* bit 0 -> PC0, bit 1 -> PC2 */
	HAL_GPIO_WritePin(BIT0_GPIO_Port, BIT0_Pin, (digito & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(BIT1_GPIO_Port, BIT1_Pin, (digito & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool HayNuevaPulsacion(GPIO_TypeDef* port, uint16_t pin, GPIO_PinState* estado_valido){
	GPIO_PinState lectura1;
	GPIO_PinState lectura2;
	bool nueva_pulsacion = false;

	lectura1 = HAL_GPIO_ReadPin(port, pin);

	if (lectura1 != *estado_valido){

		// REEMPLAZO CLAVE: Retardo relativo sin usar t0
		osDelay(pdMS_TO_TICKS(T_REBOTE_MS));

		lectura2 = HAL_GPIO_ReadPin(port, pin);

		if (lectura2 == lectura1){
			if ((*estado_valido == GPIO_PIN_SET) && (lectura2 == GPIO_PIN_RESET)){
				nueva_pulsacion = true;
			}
			*estado_valido = lectura2;
		}
	}
	return nueva_pulsacion;
}

void Display_Refrescar(void *) {
	static uint8_t digito_actual = 0;

	Display_EscribirPatron(0x00);

	Display_SeleccionarDigito(digito_actual);

	uint8_t patron = patrones[display_buffer[digito_actual] % 10];
	if (digito_actual == 2) {
		patron |= (1 << 7);
	}
	Display_EscribirPatron(patron);

	digito_actual = (digito_actual + 1) % 4;

}

void ActualizarDisplay(void *argument){
	for (;;){ // Quitamos el t0 inicial

		Display_Refrescar(NULL);

		if (crono_activo) {
			static uint16_t sub_cuenta = 0;
			sub_cuenta++;
			if (sub_cuenta >= 500) {
				sub_cuenta = 0;
				ticks_1s++;
			}
		}

		if (ticks_1s != ticks_locales) {
			uint32_t delta = ticks_1s - ticks_locales;
			ticks_locales = ticks_1s;

			if (segundos_totales >= delta) {
				segundos_totales -= delta;
			} else {
				segundos_totales = 0;
				crono_activo = false;
				HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
			}
			Display_CargarTiempo(segundos_totales);
		}
		osDelay(pdMS_TO_TICKS(2));
	}
}


void PollingBotones(void *argument){
	for (;;){
		if (HayNuevaPulsacion(SW1_GPIO_Port, SW1_Pin, &estado_sw1)) {
			crono_activo = !crono_activo;
		}

		if (HayNuevaPulsacion(SW2_GPIO_Port, SW2_Pin, &estado_sw2)) {
			if (!crono_activo) {
				Display_LimpiarPatron();
			}
		}

		osDelay(pdMS_TO_TICKS(10));
	}
}

void BT_MostrarEstado(){
	char salto = '\n';
	char separador = ':';
	char * running = "Running ";
	char * not_running = "Not running ";

	if (crono_activo)
		HAL_UART_Transmit(&huart4,(uint8_t*)running,strlen(running),100);
	else
		HAL_UART_Transmit(&huart4,(uint8_t*)not_running,strlen(not_running),100);


	uint8_t seg1 = display_buffer[0] + 48;
	uint8_t seg2 = display_buffer[1] + 48;
	uint8_t min1 = display_buffer[2] + 48;
	uint8_t min2 = display_buffer[3] + 48;

	HAL_UART_Transmit(&huart4,(uint8_t*)&min2,1,100);
	HAL_UART_Transmit(&huart4,(uint8_t*)&min1,1,100);
	HAL_UART_Transmit(&huart4,(uint8_t*)&separador,1,100);
	HAL_UART_Transmit(&huart4,(uint8_t*)&seg2,1,100);
	HAL_UART_Transmit(&huart4,(uint8_t*)&seg1,1,100);
	HAL_UART_Transmit(&huart4,(uint8_t*)&salto,1,100);
}


void nuevoMensajeUART(void * argument){
	char msj_ok[] = "OK\r\n";
	char msj_err[] = "ERROR\r\n";
	for (;;){

		if (cadena_recibida) {
			cadena_recibida = false;
			if (strncmp(rx_buffer, "START ALARM", 11) == 0) {
				HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
			}
			else if (strncmp(rx_buffer, "STOP ALARM", 10) == 0) {
				HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_4);
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
			}
			// Comando SET <segundos>
			else if (strncmp(rx_buffer, "SET ", 4) == 0) {
				if (!crono_activo) {
					int nuevo_tiempo = atoi(&rx_buffer[4]);

					if (nuevo_tiempo >= 0 && nuevo_tiempo <= 5999) {
						segundos_totales = (uint32_t)nuevo_tiempo;
						ticks_1s = 0;
						ticks_locales = 0;
						Display_CargarTiempo(segundos_totales);


						HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
					} else {

						HAL_UART_Transmit(&huart4, (uint8_t*)msj_err, strlen(msj_err), 100);
					}
				} else {
					HAL_UART_Transmit(&huart4, (uint8_t*)msj_err, strlen(msj_err), 100);
				}
			}
			// Comando START
			else if (strncmp(rx_buffer, "START", 5) == 0) {
				crono_activo = true;
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
			}
			else if (strncmp(rx_buffer, "STOP", 4) == 0) {
				crono_activo = false;
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
				HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_4);
			}
			// Comando RESET
			else if (strncmp(rx_buffer, "RESET", 5) == 0) {
				if (!crono_activo) {
					Display_LimpiarPatron();
					HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
				} else {
					HAL_UART_Transmit(&huart4, (uint8_t*)msj_err, strlen(msj_err), 100);
				}
			}
			// Comando STATUS
			else if (strncmp(rx_buffer, "STATUS", 6) == 0) {
				BT_MostrarEstado();
			}
		}
	}
}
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
	MX_TIM1_Init();
	MX_UART4_Init();
	MX_TIM8_Init();
	MX_TIM2_Init();
	/* USER CODE BEGIN 2 */
	int8_t min = segundos_totales / 60;
	uint8_t seg = segundos_totales % 60;

	display_buffer[0] = seg % 10;
	display_buffer[1] = seg / 10;
	display_buffer[2] = min % 10;
	display_buffer[3] = min / 10;

	HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
	/* USER CODE END 2 */

	/* Init scheduler */
	osKernelInitialize();

	/* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
	/* USER CODE END RTOS_MUTEX */

	/* USER CODE BEGIN RTOS_SEMAPHORES */
	/* add semaphores, ... */
	/* USER CODE END RTOS_SEMAPHORES */

	/* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
	/* USER CODE END RTOS_TIMERS */

	/* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
	/* USER CODE END RTOS_QUEUES */

	/* Create the thread(s) */
	/* creation of defaultTask */
	defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

	/* USER CODE BEGIN RTOS_THREADS */
	osThreadNew(PollingBotones,NULL,&HighPriorityTask_attributes);
	osThreadNew(ActualizarDisplay,NULL,&HighPriorityTask_attributes);
	osThreadNew(nuevoMensajeUART,NULL,&HighPriorityTask_attributes);
	/* USER CODE END RTOS_THREADS */

	/* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
	/* USER CODE END RTOS_EVENTS */

	/* Start scheduler */
	osKernelStart();

	/* We should never get here as control is now taken by the scheduler */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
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
	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
			|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
	{
		Error_Handler();
	}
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

	/* USER CODE BEGIN TIM1_Init 1 */

	/* USER CODE END TIM1_Init 1 */
	htim1.Instance = TIM1;
	htim1.Init.Prescaler = 0;
	htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim1.Init.Period = 31999;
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
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN TIM1_Init 2 */

	/* USER CODE END TIM1_Init 2 */

}

/**
 * @brief TIM2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM2_Init(void)
{

	/* USER CODE BEGIN TIM2_Init 0 */

	/* USER CODE END TIM2_Init 0 */

	TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	TIM_MasterConfigTypeDef sMasterConfig = {0};
	TIM_OC_InitTypeDef sConfigOC = {0};

	/* USER CODE BEGIN TIM2_Init 1 */

	/* USER CODE END TIM2_Init 1 */
	htim2.Instance = TIM2;
	htim2.Init.Prescaler = 21;
	htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim2.Init.Period = 1730;
	htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
	{
		Error_Handler();
	}
	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
	{
		Error_Handler();
	}
	if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
	{
		Error_Handler();
	}
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
	{
		Error_Handler();
	}
	sConfigOC.OCMode = TIM_OCMODE_PWM1;
	sConfigOC.Pulse = 865;
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN TIM2_Init 2 */

	/* USER CODE END TIM2_Init 2 */
	HAL_TIM_MspPostInit(&htim2);

}

/**
 * @brief TIM8 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM8_Init(void)
{

	/* USER CODE BEGIN TIM8_Init 0 */

	/* USER CODE END TIM8_Init 0 */

	TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	TIM_MasterConfigTypeDef sMasterConfig = {0};

	/* USER CODE BEGIN TIM8_Init 1 */

	/* USER CODE END TIM8_Init 1 */
	htim8.Instance = TIM8;
	htim8.Init.Prescaler = 4;
	htim8.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim8.Init.Period = 63999;
	htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim8.Init.RepetitionCounter = 0;
	htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	if (HAL_TIM_Base_Init(&htim8) != HAL_OK)
	{
		Error_Handler();
	}
	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&htim8, &sClockSourceConfig) != HAL_OK)
	{
		Error_Handler();
	}
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim8, &sMasterConfig) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN TIM8_Init 2 */

	/* USER CODE END TIM8_Init 2 */

}

/**
 * @brief UART4 Initialization Function
 * @param None
 * @retval None
 */
static void MX_UART4_Init(void)
{

	/* USER CODE BEGIN UART4_Init 0 */

	/* USER CODE END UART4_Init 0 */

	/* USER CODE BEGIN UART4_Init 1 */

	/* USER CODE END UART4_Init 1 */
	huart4.Instance = UART4;
	huart4.Init.BaudRate = 115200;
	huart4.Init.WordLength = UART_WORDLENGTH_8B;
	huart4.Init.StopBits = UART_STOPBITS_1;
	huart4.Init.Parity = UART_PARITY_NONE;
	huart4.Init.Mode = UART_MODE_TX_RX;
	huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart4.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart4) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN UART4_Init 2 */

	/* USER CODE END UART4_Init 2 */

}

/**
 * Enable DMA controller clock
 */
static void MX_DMA_Init(void)
{

	/* DMA controller clock enable */
	__HAL_RCC_DMA2_CLK_ENABLE();

	/* DMA interrupt init */
	/* DMA2_Stream1_IRQn interrupt configuration */
	HAL_NVIC_SetPriority(DMA2_Stream1_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DMA2_Stream1_IRQn);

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
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOC, BIT0_Pin|BIT1_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOD, SEGB_Pin|SEGD_Pin|DEC_Pin|SEGC_Pin
			|SEGG_Pin|SEGE_Pin|SEGA_Pin|SEGF_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pins : BIT0_Pin BIT1_Pin */
	GPIO_InitStruct.Pin = BIT0_Pin|BIT1_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	/*Configure GPIO pins : SW1_Pin SW2_Pin */
	GPIO_InitStruct.Pin = SW1_Pin|SW2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pins : SEGB_Pin SEGD_Pin DEC_Pin SEGC_Pin
                           SEGG_Pin SEGE_Pin SEGA_Pin SEGF_Pin */
	GPIO_InitStruct.Pin = SEGB_Pin|SEGD_Pin|DEC_Pin|SEGC_Pin
			|SEGG_Pin|SEGE_Pin|SEGA_Pin|SEGF_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_Init_2 */

	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
	/* USER CODE BEGIN 5 */
	/* Infinite loop */
	for(;;)
	{
		osDelay(1);
	}
	/* USER CODE END 5 */
}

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
