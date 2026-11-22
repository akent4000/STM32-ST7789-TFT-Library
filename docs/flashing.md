# Диагностика и прошивка SWD

Сначала выполните проверки [питания и распиновки](wiring.md). Установите BOOT0 в 0. В PowerShell можно посмотреть идентификаторы и ошибки USB-устройств:

```powershell
pnputil /enum-devices /connected /ids
pnputil /enum-devices /connected /problem
```

Сверьте устройство, которое появляется после подключения конкретного отладчика. Для CMSIS-DAP v1 ожидается USB HID, для v2 — USB bulk. Если устройство определяется как `ST-Link Debug`, используйте драйвер ST-LINK и STM32CubeProgrammer или конфигурацию OpenOCD для обнаруженного ST-LINK. Код 28 в Windows указывает на отсутствие установленного драйвера для интерфейса. [Документация OpenOCD по адаптерам](https://openocd.org/doc/html/Debug-Adapter-Configuration.html) · [Драйвер ST-LINK](https://www.st.com/en/development-tools/stsw-link009.html).

## Если подтвердился CMSIS-DAP

Выполните из папки проекта с установленным OpenOCD и его каталогом скриптов. Конфигурация учитывает соединение без провода NRST. На первом шаге устанавливается связь, читается `DBGMCU_IDCODE` и проверяется геометрия банка Flash.

```powershell
openocd -f tools/cmsis-dap-stm32f1.cfg -c "init; halt; mdw 0xE0042000 1; flash probe 0; resume; shutdown"
```

Проверьте, что отвечает именно STM32F103C8T6. После подтверждения цели прошейте и верифицируйте ELF:

```powershell
openocd -f tools/cmsis-dap-stm32f1.cfg -c "program build/Debug/STM32-ST7789-TFT-Library.elf verify reset exit"
```

При использовании BIN добавьте адрес `0x08000000` после `exit`. Успешное сравнение Flash подтверждает запись файла. Результат на дисплее фиксируется отдельно. [Руководство OpenOCD по прошивке](https://openocd.org/doc/html/Flash-Programming.html).

## Если подтвердился ST-LINK

Для проверенного адаптера `0483:374B` с прошивкой `V2J32M22` используйте OpenOCD 0.12.0 и `tools/stlink-stm32f1.cfg`. Профиль выбирает `dapdirect_swd` и 240 кГц. Ошибка `unable to find a matching CMSIS-DAP device` при использовании `interface/cmsis-dap.cfg` возникает на этапе поиска USB-адаптера.

Диагностика из каталога проекта. Команда временно останавливает ядро, читает идентификатор МК и размер Flash, затем возобновляет выполнение.

```sh
openocd -f tools/stlink-stm32f1.cfg -c "init; halt; flash probe 0; resume; shutdown"
```

После подтверждения цели и питания запись и верификация выполняются так.

```sh
openocd -f tools/stlink-stm32f1.cfg -c "program build/Debug/STM32-ST7789-TFT-Library.elf verify reset exit"
```

Для STM32CubeProgrammer используйте следующие команды.

```powershell
STM32_Programmer_CLI -l st-link
STM32_Programmer_CLI -c port=SWD mode=HOTPLUG
```

Проверьте идентификатор и сведения о микроконтроллере до записи. Затем:

```powershell
STM32_Programmer_CLI -c port=SWD mode=HOTPLUG -d build/Debug/STM32-ST7789-TFT-Library.elf -v -rst
```

[Руководство STM32CubeProgrammer](https://www.st.com/resource/en/user_manual/um2237-stm32cubeprogrammer-software-description-stmicroelectronics.pdf).

## Если связь есть, но красной заливки нет

В GDB с символами Debug прочитайте `p/x g_bringup_status` после завершения запуска:

| Статус | Значение |
|---|---|
| `0` | Сброс или выполнение начального кода |
| `1` | STM32 и SPI1 настроены, идёт инициализация TFT |
| `2` | Команды инициализации отправлены, идёт заливка |
| `3` | Запись красного поля завершена на стороне SPI |
| `4` | Режим Demo или Benchmark завершён |
| `0xe1` | Ошибка конфигурации платы |
| `0xe2` | Ошибка инициализации TFT |
| `0xe3` | Ошибка записи красного поля |
| `0xe4` / `0xe5` | Ошибка Demo / Benchmark |
| `0xe6` | Ошибка вывода приложения Monitor |

В режиме Monitor статус `4` означает, что управление передано приложению мониторинга. Приём и отрисовку очередного пакета подтверждает статус в приложении Windows.

Для `0xe5` также проверьте наличие счётчика DWT. Для `3` при неверной картинке проверьте RES, CS, D/C и наличие импульсов на PA5 и PA7. На SPI нет чтения ответа от TFT, поэтому плата может завершить отправку даже при обрыве линии. Если чистый красный отображается синим после подтверждённой прошивки, проверьте `-DTFT_COLOR_ORDER_BGR=ON` и повторите RGB-тест. Для негативных цветов отдельно проверьте `-DTFT_INVERT_COLORS=OFF`. Если цвет верен, но границы обрезаны, проверьте смещения и размеры в профиле.
