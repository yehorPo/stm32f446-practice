#include "stm32f4xx.h"
#include "bsp.h"

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

int main(void);
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void Unused_Handler(void);
void SVC_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void DebugMon_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias ("Unused_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias ("Unused_Handler")));


void Reset_Handler(void) {
	SystemInit(); // до копіювання та оновлення памʼяті бо вона ще не ініціалізована щоб з нею працювати

	uint32_t* ram_start = &_sdata;
	uint32_t* ram_end = &_edata;
	const uint32_t* src = &_sidata;

	for(uint32_t* dst = ram_start; dst < ram_end; dst++) {
		*dst = *src;
		src++;
	}

	uint32_t* bss_start = &_sbss;
	uint32_t* bss_end = &_ebss;

	for(uint32_t* dst = bss_start; dst < bss_end; dst++) {
		*dst = 0;
	}

	main();

	while(1) {

	}
}

const uint32_t __attribute__((section(".isr_vector"))) vector_table[16] = {
		(uint32_t)&_estack,
		(uint32_t)Reset_Handler,
		(uint32_t)NMI_Handler,
		(uint32_t)HardFault_Handler,
		(uint32_t)MemManage_Handler,
		(uint32_t)BusFault_Handler,
		(uint32_t)UsageFault_Handler,
		0,
		0,
		0,
		0,
		(uint32_t)SVC_Handler,
		(uint32_t)DebugMon_Handler,
		0,
		(uint32_t)PendSV_Handler,
		(uint32_t)SysTick_Handler
};

void NMI_Handler(void) {
	assert_failed("NMI_Handler", __LINE__);
}

void HardFault_Handler(void) {
	assert_failed("HardFault_Handler", __LINE__);
}

void MemManage_Handler(void) {
	assert_failed("MemManage_Handler", __LINE__);
}

void BusFault_Handler(void) {
	assert_failed("BusFault_Handler", __LINE__);
}

void UsageFault_Handler(void) {
	assert_failed("UsageFault_Handler", __LINE__);
}

void Unused_Handler(void) {
	assert_failed("Unused_Handler", __LINE__);
}
