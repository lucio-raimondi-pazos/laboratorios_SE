/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved. * @attention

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
#include "Statechart.c"
#include "Statechart_required.h"
#include "sc_types.h"
#include <stdbool.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define T_REBOTE_MS 20
#define TIME_MS 2000
#define RX_BUFFER_SIZE 64


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart4;

/* USER CODE BEGIN PV */
GPIO_PinState estado_sw1 = GPIO_PIN_SET;
GPIO_PinState estado_sw2 = GPIO_PIN_SET;
GPIO_PinState estado_sw3 = GPIO_PIN_SET;
volatile uint32_t sc_timer_countdown = 0;
volatile bool sc_timer_active = false;
volatile bool sc_timer_expired_flag = false;
sc_eventid sc_active_evid;
uint8_t rx_byte = 0;                          // Byte entrante actual
char rx_buffer[RX_BUFFER_SIZE];               // Búfer acumulador
volatile uint8_t rx_index = 0;                // Posición actual dentro del búfer
volatile bool cadena_recibida = false;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_UART4_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

typedef struct {
	sc_eventid evid;
	uint32_t start_time;
	uint32_t duration;
	bool is_active;
} StatechartTimer_t;

StatechartTimer_t sc_timer;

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

		HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
	}
}

void statechart_set_timer(Statechart* handle, const sc_eventid evid, const sc_integer time_ms, const sc_boolean periodic) {
	sc_active_evid = evid;
	sc_timer_countdown = time_ms;
	sc_timer_expired_flag = false;
	sc_timer_active = true;
}

void statechart_unset_timer(Statechart* handle, const sc_eventid evid) {
	// Stop the timer if the state is exited early
	if (sc_timer_active && sc_active_evid == evid) {
		sc_timer_active = false;
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	if (htim->Instance == TIM1) {
		if (sc_timer_active) {
			if (sc_timer_countdown > 0) { //Decrementa el contador en cada interrupcion del TIM
				sc_timer_countdown--;
			}

			if (sc_timer_countdown == 0) {
				sc_timer_active = false;
				sc_timer_expired_flag = true;
			}
		}
	}
}

bool HayNuevaPulsacion(GPIO_TypeDef* port, uint16_t pin, GPIO_PinState* estado_valido){
	GPIO_PinState lectura1;
	GPIO_PinState lectura2;
	bool nueva_pulsacion = false;

	lectura1 = HAL_GPIO_ReadPin(port, pin);

	if (lectura1 != *estado_valido){
		HAL_Delay(T_REBOTE_MS);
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
/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

	/* USER CODE BEGIN 1 */
	Statechart sc;

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */
	statechart_init(&sc);
	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_TIM1_Init();
	MX_UART4_Init();
	/* USER CODE BEGIN 2 */
	statechart_enter(&sc);
	HAL_TIM_Base_Start_IT(&htim1);
	HAL_GPIO_WritePin(verde_A_GPIO_Port, verde_A_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(amarillo_B_GPIO_Port,amarillo_B_Pin,GPIO_PIN_SET);
	char msj_ok[] = "OK\r\n";
	char msj_err[] = "ERROR\r\n";
	HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		bool comando_valido = false;

		// --- 1. ABRIR / CERRAR ---
		// Cambiamos strncmp por strstr para que sea más tolerante a espacios extra
		if ((HayNuevaPulsacion(SW1_GPIO_Port, SW1_Pin, &estado_sw1) || (cadena_recibida && strstr(rx_buffer, "ABRIR/CERRAR") != NULL))){
			if (!statechart_get_puerta_abierta(&sc)){
				statechart_set_puerta_abierta(&sc, true);
				statechart_raise_abrir_puerta(&sc);
				HAL_GPIO_WritePin(verde_A_GPIO_Port, verde_A_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(rojo_A_GPIO_Port, rojo_A_Pin, GPIO_PIN_SET);

			}
			else {
				statechart_set_puerta_abierta(&sc, false);
				statechart_raise_cerrar_puerta(&sc);
				HAL_GPIO_WritePin(rojo_A_GPIO_Port, rojo_A_Pin, GPIO_PIN_RESET);
				HAL_GPIO_WritePin(verde_A_GPIO_Port, verde_A_Pin, GPIO_PIN_SET);
			}

			if (cadena_recibida) comando_valido = true;
		}

		// --- 2. START / STOP ---
		if ((HayNuevaPulsacion(SW2_GPIO_Port, SW2_Pin, &estado_sw2)|| (cadena_recibida && strstr(rx_buffer, "STARTSTOP") != NULL))){
			statechart_raise_startStop(&sc);

			if (cadena_recibida) comando_valido = true;
		}

		// --- 3. MODO ---
		if ((HayNuevaPulsacion(SW3_GPIO_Port, SW3_Pin, &estado_sw3) || (cadena_recibida && strstr(rx_buffer, "MODO") != NULL))){
			statechart_raise_modo(&sc);

			if (statechart_get_indicador_microondas(&sc)){
				HAL_GPIO_WritePin(amarillo_B_GPIO_Port,amarillo_B_Pin,GPIO_PIN_SET);
				HAL_GPIO_WritePin(rojo_B_GPIO_Port,rojo_B_Pin,GPIO_PIN_RESET);
			}
			else{
				HAL_GPIO_WritePin(amarillo_B_GPIO_Port,amarillo_B_Pin,GPIO_PIN_RESET);
				HAL_GPIO_WritePin(rojo_B_GPIO_Port,rojo_B_Pin,GPIO_PIN_SET);
			}

			if (cadena_recibida) comando_valido = true;
		}

		if (cadena_recibida) {
			if (comando_valido) {
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_ok, strlen(msj_ok), 100);
			} else {
				HAL_UART_Transmit(&huart4, (uint8_t*)msj_err, strlen(msj_err), 100);
			}
			cadena_recibida = false; // Se limpia la bandera siempre, sea válido o no
		}

		// --- 5. LÓGICA DE ESTADOS Y TIMERS (Se mantiene igual) ---
		if (statechart_get_microondas_activo(&sc) || statechart_get_grill_activo(&sc)){
			HAL_GPIO_WritePin(amarillo_A_GPIO_Port, amarillo_A_Pin, GPIO_PIN_SET);
		}

		if (!statechart_get_microondas_activo(&sc) && !statechart_get_grill_activo(&sc)){
			HAL_GPIO_WritePin(amarillo_A_GPIO_Port, amarillo_A_Pin, GPIO_PIN_RESET);
		}

		if (sc_timer_expired_flag) {
			sc_timer_expired_flag = false;
			statechart_raise_time_event(&sc, sc_active_evid);
		}

		if (statechart_get_aviso_activo(&sc) == true) {
			HAL_GPIO_WritePin(verde_B_GPIO_Port, verde_B_Pin, GPIO_PIN_SET);
		} else {
			HAL_GPIO_WritePin(verde_B_GPIO_Port, verde_B_Pin, GPIO_PIN_RESET);
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END WHILE */

	/* USER CODE BEGIN 3 */
}
/* USER CODE END 3 */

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
	htim1.Init.Prescaler = 15;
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
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOD, rojo_A_Pin|verde_A_Pin|amarillo_A_Pin|verde_B_Pin
			|rojo_B_Pin|amarillo_B_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pins : SW1_Pin SW2_Pin SW3_Pin */
	GPIO_InitStruct.Pin = SW1_Pin|SW2_Pin|SW3_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pins : rojo_A_Pin verde_A_Pin amarillo_A_Pin verde_B_Pin
                           rojo_B_Pin amarillo_B_Pin */
	GPIO_InitStruct.Pin = rojo_A_Pin|verde_A_Pin|amarillo_A_Pin|verde_B_Pin
			|rojo_B_Pin|amarillo_B_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_Init_2 */

	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
