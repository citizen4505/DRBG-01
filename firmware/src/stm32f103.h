/*
 * stm32f103.h – adresy registrů STM32F103C8T6, které program používá
 *
 * Místo knihovny HAL nebo CMSIS tu máme vlastní malý popis registrů.
 * Každá periferie (GPIO, časovač, …) je v paměti jako blok 32bitových
 * registrů za sebou. Ten blok popíšeme strukturou (struct) a pak řekneme
 * „na adrese 0x40010800 leží struktura GPIO“ – tím vznikne GPIOA.
 *
 * Zdroj adres a pořadí registrů: referenční manuál RM0008 (ST),
 * kapitoly 7 (RCC), 9 (GPIO), 15 (TIM2–TIM5), a PM0056 (jádro Cortex-M3).
 */
#ifndef STM32F103_H      /* „include guard“: když se soubor vloží dvakrát, */
#define STM32F103_H      /* druhé vložení se přeskočí (jinak chyba duplicity) */

#include <stdint.h>      /* typy s přesnou šířkou: uint8_t = 8 bitů, uint32_t = 32 bitů */

/*
 * volatile = „hodnota se může změnit sama od sebe“ (hardware, přerušení).
 * Překladač pak každé čtení/zápis opravdu provede a nevyhodí ho
 * jako zbytečný. U registrů je to nutnost.
 */
#define REG volatile uint32_t

/* ---------- RCC – hodiny a zapínání periferií (RM0008 kap. 7.3) ---------- */
typedef struct {
    REG CR;        /* 0x00 řízení oscilátorů HSI/HSE/PLL */
    REG CFGR;      /* 0x04 výběr zdroje hodin, děličky, násobička PLL */
    REG CIR;       /* 0x08 */
    REG APB2RSTR;  /* 0x0C */
    REG APB1RSTR;  /* 0x10 */
    REG AHBENR;    /* 0x14 */
    REG APB2ENR;   /* 0x18 zapnutí hodin pro GPIO, AFIO, … */
    REG APB1ENR;   /* 0x1C zapnutí hodin pro TIM2–TIM4, … */
} RCC_t;           /* typedef: nový název typu, píšeme RCC_t místo struct {...} */

#define RCC   ((RCC_t *) 0x40021000u)  /* číslo adresy přetypované na ukazatel na strukturu */

#define RCC_CR_HSEON      (1u << 16)   /* 1u = jednička bez znaménka; << 16 = posun na bit 16 */
#define RCC_CR_HSERDY     (1u << 17)
#define RCC_CR_PLLON      (1u << 24)
#define RCC_CR_PLLRDY     (1u << 25)

#define RCC_APB2ENR_AFIOEN (1u << 0)
#define RCC_APB2ENR_IOPAEN (1u << 2)
#define RCC_APB2ENR_IOPBEN (1u << 3)
#define RCC_APB1ENR_TIM3EN (1u << 1)
#define RCC_APB1ENR_TIM4EN (1u << 2)

/* ---------- FLASH – čekací cykly paměti (RM0008 kap. 3.3.3) ---------- */
typedef struct {
    REG ACR;       /* 0x00 latence a předčítání */
} FLASH_t;
#define FLASH ((FLASH_t *) 0x40022000u)

/* ---------- GPIO – vstupy/výstupy (RM0008 kap. 9.2) ---------- */
typedef struct {
    REG CRL;       /* 0x00 nastavení pinů 0–7 (4 bity na pin) */
    REG CRH;       /* 0x04 nastavení pinů 8–15 */
    REG IDR;       /* 0x08 čtení stavu pinů */
    REG ODR;       /* 0x0C výstupní hodnota */
    REG BSRR;      /* 0x10 dolních 16 bitů = nastav na 1, horních 16 = nastav na 0 */
    REG BRR;       /* 0x14 nastav na 0 */
    REG LCKR;      /* 0x18 */
} GPIO_t;

#define GPIOA ((GPIO_t *) 0x40010800u)
#define GPIOB ((GPIO_t *) 0x40010C00u)

/*
 * 4bitový kód nastavení jednoho pinu = CNF[1:0] MODE[1:0]:
 *   MODE 00 = vstup, 01 = výstup 10 MHz, 10 = výstup 2 MHz, 11 = výstup 50 MHz
 *   CNF u vstupu:  10 = s pull-up/pull-down (který z nich určí bit v ODR)
 *   CNF u výstupu: 00 = push-pull, 10 = alternativní funkce push-pull (časovač)
 */
#define GPIO_VYSTUP_2MHZ      0x2u   /* CNF 00, MODE 10 */
#define GPIO_ALT_VYSTUP_2MHZ  0xAu   /* CNF 10, MODE 10 */
#define GPIO_VSTUP_PULL       0x8u   /* CNF 10, MODE 00 */

/* ---------- TIM2–TIM5 – obecné časovače (RM0008 kap. 15.4) ---------- */
typedef struct {
    REG CR1;       /* 0x00 bit 0 CEN = časovač běží, bit 7 ARPE */
    REG CR2;       /* 0x04 */
    REG SMCR;      /* 0x08 */
    REG DIER;      /* 0x0C povolení přerušení, bit 0 UIE = při přetečení */
    REG SR;        /* 0x10 příznaky, bit 0 UIF = časovač přetekl */
    REG EGR;       /* 0x14 bit 0 UG = okamžitě načti PSC/ARR */
    REG CCMR1;     /* 0x18 režim kanálů 1 a 2 (PWM, …) */
    REG CCMR2;     /* 0x1C režim kanálů 3 a 4 */
    REG CCER;      /* 0x20 zapnutí výstupů kanálů */
    REG CNT;       /* 0x24 aktuální stav čítače */
    REG PSC;       /* 0x28 předdělička: čítač tiká f / (PSC + 1) */
    REG ARR;       /* 0x2C strop: po dosažení ARR čítač začne od 0 */
    REG RCR;       /* 0x30 */
    REG CCR1;      /* 0x34 porovnávací hodnota kanálu 1 (střída PWM) */
    REG CCR2;      /* 0x38 */
    REG CCR3;      /* 0x3C */
    REG CCR4;      /* 0x40 */
} TIM_t;

#define TIM3 ((TIM_t *) 0x40000400u)
#define TIM4 ((TIM_t *) 0x40000800u)

#define TIM_CR1_CEN   (1u << 0)
#define TIM_CR1_ARPE  (1u << 7)
#define TIM_DIER_UIE  (1u << 0)
#define TIM_SR_UIF    (1u << 0)
#define TIM_EGR_UG    (1u << 0)

/* ---------- SysTick – časovač v jádře Cortex-M3 (PM0056 kap. 4.5) ---------- */
typedef struct {
    REG CTRL;      /* bit 0 zapnout, bit 1 přerušení, bit 2 hodiny = jádro */
    REG LOAD;      /* odpočítává se od LOAD k 0 */
    REG VAL;
    REG CALIB;
} SysTick_t;
#define SYSTICK ((SysTick_t *) 0xE000E010u)

/* ---------- NVIC – řadič přerušení (PM0056 kap. 4.3) ---------- */
#define NVIC_ISER0  (*(volatile uint32_t *) 0xE000E100u)  /* povolení přerušení 0–31 */
#define NVIC_IPR    ((volatile uint8_t  *) 0xE000E400u)   /* priorita: 1 bajt na přerušení */
#define SCB_SHPR3   (*(volatile uint32_t *) 0xE000ED20u)  /* priorita SysTick (bity 31:24) */

/* Čísla přerušení z tabulky vektorů (RM0008 kap. 10.1.2) */
#define IRQ_TIM3  29
#define IRQ_TIM4  30

/*
 * Priority: u STM32F1 platí jen horní 4 bity bajtu, tj. 0x00, 0x10, … 0xF0.
 * MENŠÍ číslo = VYŠŠÍ priorita. Vstup z GM trubice (později) dostane
 * nejvyšší prioritu, displej a SysTick nižší.
 */

/* Zakázání/povolení všech přerušení – instrukce procesoru vložené přímo do C */
static inline void preruseni_zakaz(void)  { __asm volatile ("cpsid i" ::: "memory"); }
static inline void preruseni_povol(void)  { __asm volatile ("cpsie i" ::: "memory"); }

#endif /* STM32F103_H */
