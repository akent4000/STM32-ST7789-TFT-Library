# Диагностика и прошивка SWD

Сначала выполните проверки [питания и распиновки](wiring.md). Установите BOOT0 в 0. В PowerShell можно посмотреть идентификаторы и ошибки USB-устройств:

```powershell
pnputil /enum-devices /connected /ids
pnputil /enum-devices /connected /problem
```

Проверьте, что при подключении ST-LINK Windows обнаруживает отладчик. При коде ошибки 28 проверьте установку [драйвера ST-LINK](https://www.st.com/en/development-tools/stsw-link009.html).

## Если подтвердился ST-LINK

Перед прошивкой отключите PC Monitor от ST-LINK и завершите сеанс отладки. В VS Code выберите пресет `Demo` или `Monitor`, выполните `CMake: Configure` и выберите `Flash` через `CMake: Set Launch/Debug Target`. Команда ▶ запустит сборку и STM32CubeProgrammer с проверкой записи и сбросом платы.

Для ручной прошивки ниже показаны команды для демо. Для мониторинга ПК замените `build/Demo` на `build/Monitor`.

### OpenOCD

Для адаптера `0483:374B` с прошивкой `V2J32M22` в OpenOCD 0.12.0 используются встроенные конфигурации ST-LINK и STM32F1, транспорт `dapdirect_swd` и частота 240 кГц.

Диагностика из каталога проекта. Команда временно останавливает ядро, читает идентификатор МК и размер Flash, затем возобновляет выполнение.

```sh
openocd -f interface/stlink-dap.cfg -c "transport select dapdirect_swd" -f target/stm32f1x.cfg -c "reset_config none; adapter speed 240; init; halt; flash probe 0; resume; shutdown"
```

После подтверждения цели и питания запись и верификация выполняются так.

```sh
openocd -f interface/stlink-dap.cfg -c "transport select dapdirect_swd" -f target/stm32f1x.cfg -c "reset_config none; adapter speed 240; program build/Demo/STM32-ST7789-TFT-Library.elf verify reset exit"
```

### STM32CubeProgrammer

Проверьте подключение через SWD.

```powershell
STM32_Programmer_CLI -l st-link
STM32_Programmer_CLI -c port=SWD mode=HOTPLUG
```

Проверьте идентификатор и сведения о микроконтроллере до записи. Затем:

```powershell
STM32_Programmer_CLI -c port=SWD mode=HOTPLUG -d build/Demo/STM32-ST7789-TFT-Library.elf -v -rst
```

[Руководство STM32CubeProgrammer](https://www.st.com/resource/en/user_manual/um2237-stm32cubeprogrammer-software-description-stmicroelectronics.pdf).

## Диагностика запуска

Загрузите в GDB соответствующий ELF и прочитайте статус командой `p/x (unsigned int)g_app_status`.

| Статус | Значение |
|---|---|
| `0` | Сброс или выполнение начального кода |
| `1` | STM32 и SPI1 настроены, идёт инициализация TFT |
| `2` | Команды инициализации отправлены |
| `3` | Дисплей готов, в Demo отправлено красное поле |
| `4` | Завершена страница графики Demo или запущен Monitor |
| `5` | Завершена страница текста Demo |
| `0xe1` | Ошибка конфигурации платы |
| `0xe2` | Ошибка инициализации TFT |
| `0xe3` | Ошибка записи красного поля |
| `0xe4` | Ошибка Demo |
| `0xe6` | Ошибка вывода приложения Monitor |

В Demo после цветовых полей статус остаётся `3` до завершения первой страницы, затем чередуются `4` и `5`. В режиме Monitor статус `4` означает, что управление передано приложению мониторинга. Приём и отрисовку очередного пакета подтверждает статус в приложении Windows.

Для `3` при неверной картинке проверьте RES, CS, D/C и наличие импульсов на PA5 и PA7. На SPI нет чтения ответа от TFT, поэтому плата может завершить отправку даже при обрыве линии. Если чистый красный отображается синим после подтверждённой прошивки, проверьте `-DTFT_COLOR_ORDER_BGR=ON` и повторите RGB-тест. Для негативных цветов отдельно проверьте `-DTFT_INVERT_COLORS=OFF`. Если цвет верен, но границы обрезаны, проверьте смещения и размеры в профиле.
