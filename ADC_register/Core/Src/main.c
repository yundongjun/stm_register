#include "main.h"

volatile int buttonFlag = 0;

void EXTI15_10_IRQHandler(void)
{
	if(EXTI->PR & (0x1 << 12))
	{
		EXTI->PR = (0x1 << 12);    // 인터럽트 클리어
		buttonFlag = !buttonFlag;
	}
}

int main(void)
{
  RCC->AHBENR |= (0x1UL << 17);
  RCC->APB2ENR |= (0x1UL << 0);
  RCC->AHBENR |= (0x1 << 28);
  RCC->APB1ENR |= (0x1UL << 1);

  GPIOA->MODER &= ~(0x3 << (11 * 2));
  GPIOA->MODER |= (0x1 << (11 * 2));

  GPIOA->OTYPER &= ~(0x1 << 11);

  GPIOA->OSPEEDR &= ~(0x3 << (11 * 2));
  GPIOA->OSPEEDR |= (0x3 << (11 * 2));

  GPIOA->PUPDR &= ~(0x3 << (11 * 2));

  /////////////////////////////////////////////////////////////////////////

  GPIOA->MODER &= ~(0x3 << (12 * 2));  // 입력 모드 (00)
  GPIOA->PUPDR |=  (0x1 << (12 * 2));  // 풀업 설정

  //YSCFG_EXTICR4는 STM32 MCU에서 EXTI (External Interrupt) 라인 12, 13, 14, 15에 연결할 GPIO 포트를 설정하는 레지스터
  SYSCFG->EXTICR[3] &= ~(0xF << 0);  // 클리어
  SYSCFG->EXTICR[3] |=  (0x0 << 0);  // GPIOA 선택 (0)

  //Interrupt mask register (EXTI_IMR1) => EXTI 라인 12번 인터럽트 활성화 (마스크 해제)
  EXTI->IMR |= (0x1 << 12);
  // Rising trigger selection register (EXTI_RTSR1)
  // 상승 엣지 트리거 활성화 (RTSR)
  EXTI->RTSR |= (0x1 << 12);

  // 하강엣지 비활성화
  EXTI->FTSR &= ~(0x1 << 12);

  NVIC_SetPriority(EXTI15_10_IRQn, 2);
  NVIC_EnableIRQ(EXTI15_10_IRQn);

  //////////////////////////////////////////////////////////////////////////
  GPIOA->MODER &= ~(0x3 << (6 * 2));
  GPIOA->MODER |= (0x2 << (6 * 2));

  GPIOA->AFR[0] &= ~(0xF << (6 * 4));
  GPIOA->AFR[0] |=  (0x2 << (6 * 4));

  TIM3 -> PSC = 64-1;
  TIM3 -> ARR = 1000-1;

  TIM3->CCMR1 &= ~(0xFF);        // 먼저 클리어 (CC1S, OC1M, OC1PE)
  TIM3->CCMR1 |= (0x6 << 4);     // OC1M = 110 (PWM mode 1)
  TIM3->CCMR1 |= (0x1 << 3);       // OC1PE = 1 (출력 프리로드 활성화)

  // CCER (Capture/Compare enable register)
  // CC1 활성화, 출력극성 정상(비반전)
  TIM3->CCER |= (0x1 << 0);  // CC1E = 1

  // 타이머 카운터 초기화
  TIM3->CNT = 0;

  // 타이머 자동 재로드 프리로드 활성화
  TIM3->CR1 |= (0x1 << 7); // ARPE = 1

  // 타이머 시작
  TIM3->CR1 |= (0x1 << 0); // CEN = 1

  //////////////////////////////////////////////////////////////////////////

  GPIOA->MODER &= ~(0x3 << (0 * 2));
  GPIOA->MODER |= (0x3 << (0 * 2));  //Alternate function mode

  ADC1->SMPR2 &= ~(0x7 << (0 * 3)); // ADC 읽는 시간 clock 설정
  ADC1->SMPR2 |=  (0x3 << (0 * 3));

  ADC1->SQR1 &= ~ADC_SQR1_SQ1;			// 변환 순서 지정
  ADC1->SQR1 |= 0 << ADC_SQR1_SQ1_Pos;

  ADC1->CR |= ADC_CR_ADEN;

  while (1)
  {
	  if(buttonFlag) {
		  GPIOA->BSRR = (0x1 << 11);
	  } else {
		  GPIOA->BSRR = (0x1 << (11 + 16));
	  }

	  ADC1->CR |= ADC_CR_ADSTART;
	  while(!(ADC1->ISR & ADC_ISR_EOC));
	  uint16_t adcValue = ADC1->DR;
	  uint32_t ledValue = (adcValue * 1000) / 4000;

	  TIM3->CCR1 = ledValue;
  }
}
