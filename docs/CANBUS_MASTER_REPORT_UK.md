# Mazda 3 BK — зведений звіт CANBUS та бортового комп'ютера
22.12.2026. Ціль: BK 2007 ZJ-VE 1.4 MTX, автоматичний клімат, MT8163 Android 9, Raise RZ-MZD05. Статус: фінальна консолідація поточного погодженого обсягу; не суцільне читання кожного файла. Перевірено дерева п'яти репозиторіїв, ключові документи та попередні результати. Схеми, PCB, сторонні BIN виключені. Не є OEM DBC.

## 1. Репозиторії
- [mt8163_canbus](https://github.com/14vvp93/mt8163_canbus): основна база; [архітектура](ARCHITECTURE.md), [статус](STATUS.md), [дослідження](research/README.md). 331 Markdown першоджерело у фінальній звірці, включно з нерелевантними.
- [public_worker](https://github.com/14vvp93/public_worker): 83 текстові матеріали у фінальній інвентаризації; історичний аналіз, міграція [MIGRATION](MIGRATION.md); [AutoCanUpgrade](https://github.com/14vvp93/public_worker/blob/main/artifacts/AutoCanUpgrade/reports/ANALYSIS_UK.md). Не дублювати перенесені дослідження.
- [mt8163_esp32](https://github.com/14vvp93/mt8163_esp32): пасивний сніфер, 125/500 кбіт/с, USB, CSV, маркери, лічильники втрат. README містить історичні Wi-Fi інструкції; актуальна USB-only версія має чергу 4096, старий опис 1024 не слід вважати актуальним. Маркер не дорівнює фізичній події, час хоста не дорівнює часу шини.
- mt8163_tools та mt8163_launcher і їх копії виключено за вказівкою власника.

## 2. Архітектура і стратегія
Зберігати штатний bootloader та функціональність Raise V0113, V0112 резервна копія. Нативний COBS/CRC16 UART 19200 — довгостроковий окремий кандидат, не штатний протокол. Не змішувати CAN ID та UART ID. Єдине володіння UART, обмежені черги, контроль свіжості, невідоме/застаріле не перетворювати на нуль. Стендові тести не дорівнюють фізичній перевірці.
MS-CAN 125 кбіт/с OBD 3/11; HS-CAN 500 кбіт/с OBD 6/14. Не передавати експериментальні кадри в HS-CAN. Не змішувати покоління BK/BL, комплектації та шини.

## 3. Каталог MS-CAN
D0 перший байт, U(i,j)=256*Di+Dj. Позначення: джерело = гіпотеза/зовнішня документація; спостереження = лог; статичне = код; фізичне = результат власника. Повна карта: [BK reference](research/can/MAZDA3_BK_2007_CAN_REFERENCE.md), [Dropbox XLSX](research/can/DROPBOX_MAZDA3_XLSX.md).

| ID | DLC | Дані та межі |
|---|---:|---|
|023|1|40 постійне, сенс невідомий|
|201|8|RPM U(0,1), швидкість U(4,5)/100, педаль D6/2 кандидат; калібрування на цільовому авто потрібне|
|265|2|D0&20 лівий, &40 правий, обидва аварійна фаза|
|285|3|D0&20 ON, &40 ключ/ACC кандидат; 00/40/60|
|28F|8|LCD, INFO/CLOCK, див. нижче|
|290|8|C0 + 7 символів|
|291|8|87 + 5 символів та padding у Raise; 85 у інших реалізаціях|
|292|8|0000000020000000 у порівнюваних логах; сенс невідомий|
|295|7|нульовий у логах, HVAC/defrost гіпотеза|
|2A0|4|клімат, BCD setpoint, AMB, вентилятор, напрямки|
|400|8|середня швидкість, миттєва/середня витрата, запас ходу|
|401|1|стан LCD/БК/годинника, не команда INFO|
|420|8|D0−40 ОЖ, D2 циклічний паливний лічильник, масштаб 0.1/0.2 мл спірний; D1 відстань 0.2м за XLSX не підтверджено|
|433|8|двері D0 bits7..4 двері, hatch08 кандидат; D3 ручник01/реверс02/high beam40; температура складніша|
|460|8|ремінь/стан систем кандидат, полярність невідома|
|4F0|6|конфігурація/ідентифікація кандидат|
|4F3/4F4|8|частини VIN, не показувати без потреби|
|4FA|3|1185C8 у зовнішньому логу, невідомий|
|501/511|3|живлення/пробудження, джерело не встановлено|
|50C|3|стан радіо, 110200 у SimpleSoft|
|581/583/58C/591/593|?|події за XLSX, не підтверджені для цільового BK|

HS-каталог окремо у BK reference: 082 кермо, 090 yaw/accelerations, 190/205 brake, 201 рух, 20F pressure/speed, 211 ABS, 218 ATX temp, 228 ATX, 231 gear, 250 load/TPS/IAT, 420 coolant, 424 load/pressure, 430 fuel level, 433 body, 4B0 wheel speeds, 4DA steering, 4EA/4EC cruise, 4F2 odometer candidate. Не переносити HS формули автоматично на MS. AiM XML/DBC має помилки DLC/endian; не імпортувати без перевірки.

## 4. 400/401 — БК
400: U(2,3)/10 миттєва, U(4,5)/10 середня витрата, U(6,7) запас ходу — кандидати; FFFE/FFFF службові. Середня швидкість D1 у Raise vs U(0,1) у зовнішніх джерелах; D0 може містити прапорці. Stock UART FC40 передає перетворені дані, не raw CAN і не миттєву швидкість. [Статичний розбір](research/can/RAISE_SPEED_RPM.md): маски D2/D4 3F у внутрішніх полях, D4 1F у UART, D6 07. Не декодувати UART як CAN без урахування масок.
401 XLSX: 00 БК,04 час,20/24 INFO,0C/08 clock adjust; це неповна гіпотеза. Логи SimpleSoft містять також 09,0D,28,2C,AC,64. Raise коротке INFO не змінює 401, довге змінює clock state. Не вважати 401 presence підтвердженням ACC або BC mode.
[Reset capture](research/display/N12_SIMPLESOFT_RESET_CAPTURE.md): 5397 кадрів/32с, 400 0000FFFE00480110 -> 0000FFFEFFFE0110 -> 00FEFFFEFFFE0110; 401 24->AC і 2C->64 приблизно за 23мс до змін 400. Підтримує reset після ~1.4–1.5с INFO, не точний поріг. SimpleSoft long NEXT; бажаний Raise long PREV — різні політики.

## 5. LCD і зовнішні реалізації
28F D0 80 базовий,40 CD IN,20 MD IN,10 ST,08 Dolby,04 RPT,02 RDM,01 AF. D1 80 PTY,40 TA,20 TP,10 AUTO-M. D3 20 colon,10 apostrophe,04/02 dots,01 radio (XLSX). D4 20 базовий,08 INFO,10 CLOCK,80 змінюється з контентом/кнопками, не універсальний DIS ON. D7 10/08 H/M кандидати,04/02 time format,01 базовий у XLSX. Повна карта та обмеження у Dropbox XLSX.
| Реалізація | idle / INFO / CLOCK D4 | період | особливість |
|---|---|---|---|
|Nano 2018|A0/A8/B0|250мс|D0=80, INFO2 D0=81|
|FREE|A0/A8/B0|250мс|D0=80/A0/C0, 290/291 перед 28F|
|STM32 2019–2024|A0/A8/B0|250мс|D1=10/20, INFO2 81, D1 різний за роками|
|MANYA|20 normal; A8/A0 pulse|250мс|один high для next, чотири для reset; 290/291/28F|
|chencaidy STM32|20/28|~102мс|негайний press/release UART, без 401 gate|
|NRoach/subnebula|20/28/30|100мс|один redraw, falling edge|
|SimpleSoft|A0 outside,20 menu,28/30|~212–215мс|D7=10/08, 292 групується|
|Raise|залежить від trial|~108–200мс|401 gate, stock UART і scheduler|
Джерела: [Dropbox source comparison](research/display/N12_DROPBOX_SUNREKAX_COMPARISON.md), [open implementations](research/display/N12_BK_INFO_OPEN_IMPLEMENTATIONS.md), [global research](research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md), [AVR](../research/avr/ANALYSIS.md). Не всі реалізації незалежні; не всі фізично перевірені. Окремий універсальний DIS ON не встановлений.

## 6. Raise vs SimpleSoft — фізичні результати
[Field result](research/display/N12_TRIPCOMPUTER_FIELD_RESULT.md): long MODE на release відкриває TripComputer, short MODE вихід, timeout 10с, NEXT не змінює музику. ON підтверджено, штатна сторінка БК не змінюється.
[Owner capture](research/display/N12_RAISE_OWNER_CAPTURE.md): 5098 кадрів, 29с, 19 ID; точні чотири SimpleSoft 28F відтворені. CLOCK працює, коротке INFO без 401 transition, 400 постійний. SimpleSoft 20 ID, додатковий 50C, 501/511 циклічні, 400 змінюється при reset. 292 ~98мс Raise vs ~216мс SimpleSoft; 295 ~198/199мс.
[Capture2](research/display/N12_SIMPLESOFT_CAPTURE2.md): 13961 кадрів/82.69с, 28F A0/20/28/30, 291 trailing zeros, 292 D4=20. Settings entry A0->20, exit 20->A0. Точні часові прив'язки фізичних кнопок не всюди є.
[Group trial](research/display/N12_BK_LCD_GROUP_TRIAL.md): 292 відстає ~58мс Raise vs 5–9мс SimpleSoft; групування перевірено, не вирішило БК за [cold start](research/display/N12_MARKED_COLD_START.md).

## 7. Журнал невдалих і незавершених експериментів
| Експеримент | Висновок |
|---|---|
|UART 06 02 80|MD IN, відхилено|
|06 00 80 long 2000ms|округлення годинника, INFO-consistent, не доказ BC|
|Зміна тривалості|не усунула проблему|
|Точні SimpleSoft 28F|відтворено, БК не працює|
|Групування 292|не допомогло|
|50C 110200 periodic|44 кадри ~623мс, 501/511 ближче до SimpleSoft, коротке INFO без 401 transition|
|Startup 20->A0, Hello clear, Settings pre-entry|не кваліфіковано фізично; історичний CI #141 перевищення Flash 236 байтів, актуальний стан потребує перевірки|
|50C startup 0C0100->010200 та 58C|гіпотеза з XLSX/BL, не підтверджено власними логами|
Див. [startup trial](research/display/N12_BK_LCD_STARTUP_TRIAL.md), [radio hypothesis](research/display/N12_RADIO_POWER_50C.md). Не повторювати відхилені варіанти як нові. Не змішувати кілька нових змін в одному фізичному тесті.

## 8. Клімат, температура та кузов
433 двері: XLSX 80 FL,40 FR,20 RL,10 RR,08 hatch; зовнішні джерела суперечать сторонам, цільові марковані записи мають пріоритет. Stock UART копіює high nibble, тому hatch08 може втрачатися. D3 ручник01, reverse02, high beam40 кандидати; dipped/parking невідомі.
Температура XLSX raw/4+4 не підтверджена; stock ambient C2=(((D5&3)*64)+(D6>>2)+40)&255, позитивний кандидат C2−100. PJCAN D1.0/D5.0 control, D2/D6 magnitude; знак/масштаб потребують перевірки. Не використовувати неперевірену cabin formula.
2A0 setpoint t=10*(D1>>4)+(D1&15); кандидат t+0.5 якщо D2&38, D3&78==0 special FE. D0 AMB bit1. Іконки, вентилятор, A/C, напрямки потребують фізичної звірки. [XLSX](research/can/DROPBOX_MAZDA3_XLSX.md), [CAN reference](research/can/MAZDA3_BK_2007_CAN_REFERENCE.md), [PJCAN](../research/pjcan/CAPABILITIES.md).

## 9. Android та UART
Stock Raise recovered RX dispatch 15 IDs: 086,285,2A0,39E,3F3,400,401,433,43E,445,470,482,48B,79D,7FF. 201 відсутній у цій таблиці; stock миттєва швидкість/RPM не підтверджені. FC40 — БК, не speed/RPM. Mode1 2E ID LEN DATA complement sum; mode2 FC LEN+3 ID DATA additive sum, 8 data -> 0B. [UART](research/protocol/RAISE_UART_COMMANDS.md), [speed](research/can/RAISE_SPEED_RPM.md).
Android тестер і dashboard — окремий шлях; показувати raw, decoded, unavailable, freshness. [Stable dashboard](research/android/BK_STABLE_DASHBOARD.md). Не видавати demo launcher за live CAN. AutoCANUpgrade MT8163 /dev/ttyS2, fallback baud 38400; це шлях updater, не доказ усіх runtime налаштувань. Updater може видаляти /mnt/sdcard/raise перед пошуком. Не змішувати IAP D9/69 з runtime FC/FD.

## 10. План без повторів
1. Врахувати вже отриманий результат [розширеного startup audit](https://github.com/14vvp93/mt8163_canbus/actions/runs/51123191053), перевірити 58C та перехідні 50C, перші 401/28F, 400, маркери і втрати. Відсутність у неповному записі не доводить відсутність на шині.
2. Перевірити актуальний CI startup trial, точний deployed commit та фізичний результат; не повторювати steady-state 50C.
3. Порівняти початковий стан DIS і повний press/release, 401/400 feedback. Підтвердити джерело кадрів, не вводити 501/511/58C без доказів.
4. Пасивний декодер: розширити перевіреними 201/265/285/400/420/433/2A0, invalid/stale, raw unknown. Калібрувати спірні поля.
5. Зберігати таблицю фізичних результатів і CI окремо; один новий фактор на тест.
6. Не повторювати архівний аудит без конкретної нової гіпотези. Власник погодив припинення аналізу 12 великих залишкових файлів public_worker.

## 11. Висновок
Найсильніший доказ: Raise вже відтворював чотири 28F SimpleSoft, але дисплей залишався в іншому стані. Це підтримує пошук передумов/ініціалізації, не доводить конкретну відсутню команду. XLSX корисний як каталог, а не незалежне підтвердження BL-подібних startup повідомлень. 400 дає альтернативний пасивний шлях відображення БК в Android. Прошивка та апаратні налаштування цим звітом не змінені.

## 12. Перевірений результат розширеного аудиту записів
[CI 51123191053](https://github.com/14vvp93/mt8163_canbus/actions/runs/51123191053) success. Вісім записів, з них чотири дуже короткі (7/35/19/11 кадрів). Три довгі SimpleSoft: 13961/7583/5397 кадрів, 50C відповідно134/71/51, медіани619.68/619.45/618.39мс. Усі256 payload110200; 0C0100/010200 відсутні. 58C відсутній у всіх восьми записах. Raise latest5098 кадрів без50C. Це не доводить відсутність при електричному startup поза записом. Clock capture132/134 найближчих501 мають110200, не доказ спільного передавача. Не повторювати ізольований steady-state50C як нову гіпотезу.

## 13. Доповнення після ревізії
- ADC selector4 bins112–379 VOL-,380–751 VOL+,752–1218 scan,1219–1822 preset,1823–2463 MODE,2464–3086 mute,3087–4095 idle. Модель1кОм не фізичне вимірювання BK. CAN470 тільки00/30/31/08, не MODE/PREV/NEXT.
- SimpleSoft Mazda14 UART16 speed/RPM candidate,20 keys,24 doors with D0 bit0 gate; Raise Old12 keys,40 doors/trip depending framing,21 climate,27 ambient. Не змішувати профілі. Door gate не доведена причина відсутності дверей.
- PJCAN scanner06 337B,16 records,500ms poll, not lossless. D1 API temperature not CAN ID. No confirmed BK cabin DID; BL formula raw/4+3.5 not calibrated.
- Stock code classification100%, candidate code93.01%,300 unknown-only contexts. CAN buffers512 each UART RX512 TX256. No semantic closure or guaranteed malformed-input safety.
- Migration178 files includes code/JSON,20 excluded; pinned source dedup only, current hashes not rechecked. Ten excluded CAN/EATC/PJCAN archive documents reviewed separately.
- public_worker five mixed documents screened by relevant terms, not full reads; MANIFEST-SUMMARY спочатку повернув404, згодом прочитаний за правильним шляхом; CONTROL_CAR_CLIMATE permission не доказ CAN реалізації. No new firmware or hardware work.

## 14. Індекс пакетних звітів (33)
- [MASTER_REVIEW_ARCHITECTURE_UK.md](research/MASTER_REVIEW_ARCHITECTURE_UK.md)
- [MASTER_REVIEW_ARCHIVED_CAN_UK.md](research/MASTER_REVIEW_ARCHIVED_CAN_UK.md)
- [MASTER_REVIEW_ESP32_SCOPE_UK.md](research/MASTER_REVIEW_ESP32_SCOPE_UK.md)
- [MASTER_REVIEW_MIGRATION_UK.md](research/MASTER_REVIEW_MIGRATION_UK.md)
- [MASTER_REVIEW_PUBLIC_WORKER_UK.md](research/MASTER_REVIEW_PUBLIC_WORKER_UK.md)
- [MASTER_REVIEW_STATUS_UK.md](research/MASTER_REVIEW_STATUS_UK.md)
- [MASTER_REVIEW_ANDROID_BRIDGE_UK.md](research/android/MASTER_REVIEW_ANDROID_BRIDGE_UK.md)
- [MASTER_REVIEW_ANDROID_FIELD_UK.md](research/android/MASTER_REVIEW_ANDROID_FIELD_UK.md)
- [MASTER_REVIEW_BK_REFERENCE_UK.md](research/can/MASTER_REVIEW_BK_REFERENCE_UK.md)
- [MASTER_REVIEW_CAN_HANDLERS_UK.md](research/can/MASTER_REVIEW_CAN_HANDLERS_UK.md)
- [MASTER_REVIEW_CAN_TRANSPORT_UK.md](research/can/MASTER_REVIEW_CAN_TRANSPORT_UK.md)
- [MASTER_REVIEW_TELEMETRY_UK.md](research/can/MASTER_REVIEW_TELEMETRY_UK.md)
- [MASTER_REVIEW_CLIMATE_SPI_UK.md](research/display/MASTER_REVIEW_CLIMATE_SPI_UK.md)
- [MASTER_REVIEW_HVAC_COMPOSITION_UK.md](research/display/MASTER_REVIEW_HVAC_COMPOSITION_UK.md)
- [MASTER_REVIEW_LCD_ADDENDUM_UK.md](research/display/MASTER_REVIEW_LCD_ADDENDUM_UK.md)
- [MASTER_REVIEW_LCD_SOURCES_UK.md](research/display/MASTER_REVIEW_LCD_SOURCES_UK.md)
- [MASTER_REVIEW_NATIVE_BC_UK.md](research/display/MASTER_REVIEW_NATIVE_BC_UK.md)
- [MASTER_REVIEW_PJCAN_UK.md](research/display/MASTER_REVIEW_PJCAN_UK.md)
- [MASTER_REVIEW_STARTUP_UK.md](research/display/MASTER_REVIEW_STARTUP_UK.md)
- [MASTER_REVIEW_STOCK_RENDER_UK.md](research/display/MASTER_REVIEW_STOCK_RENDER_UK.md)
- [MASTER_REVIEW_CAN_CLOCK_IRQ_UK.md](research/hardware/MASTER_REVIEW_CAN_CLOCK_IRQ_UK.md)
- [MASTER_REVIEW_SERVICE_AVR_UK.md](research/protocol/MASTER_REVIEW_SERVICE_AVR_UK.md)
- [MASTER_REVIEW_UART_UK.md](research/protocol/MASTER_REVIEW_UART_UK.md)
- [MASTER_REVIEW_IAP_UK.md](research/recovery/MASTER_REVIEW_IAP_UK.md)
- [MASTER_REVIEW_KEY_TRANSPORT_UK.md](research/recovery/MASTER_REVIEW_KEY_TRANSPORT_UK.md)
- [MASTER_REVIEW_RELIABILITY_UK.md](research/recovery/MASTER_REVIEW_RELIABILITY_UK.md)
- [MASTER_REVIEW_RESIDUAL_REFERENCE_UK.md](research/recovery/MASTER_REVIEW_RESIDUAL_REFERENCE_UK.md)
- [MASTER_REVIEW_RUNTIME_UK.md](research/recovery/MASTER_REVIEW_RUNTIME_UK.md)
- [MASTER_REVIEW_STATIC_RUNS_UK.md](research/recovery/MASTER_REVIEW_STATIC_RUNS_UK.md)
- [MASTER_REVIEW_UPDATER_BOUNDARY_UK.md](research/recovery/MASTER_REVIEW_UPDATER_BOUNDARY_UK.md)
- [MASTER_REVIEW_V0113_FOUNDATIONS_UK.md](research/recovery/MASTER_REVIEW_V0113_FOUNDATIONS_UK.md)
- [MASTER_REVIEW_V0113_INTEGRATION_UK.md](research/recovery/MASTER_REVIEW_V0113_INTEGRATION_UK.md)
- [MASTER_REVIEW_UK.md](../research/pjcan/MASTER_REVIEW_UK.md)

Індекс перевірено за поточним деревом main. Це кількість звітів, не унікальних першоджерел. Реєстри нижче визначають межі завершеної консолідації; точна кількість повністю прочитаних унікальних першоджерел не встановлена.

## 15. Остаточна звірка обсягу
- [Основний реєстр](research/AUDIT_LEDGER_RECONCILIATION.md): 331 Markdown, 304 згадки за назвами, 27 без збігів. [Рішення щодо 27](research/AUDIT_LEDGER_RESIDUAL_SCOPE.md): 3 повністю, 3 частково, 21 виключено за тематикою назви. Збіги не доказ читання.
- [public_worker](research/AUDIT_LEDGER_PUBLIC_WORKER.md): 83 текстові файли, 12 повністю, 5 частково, 11 SHA-дублікатів, 43 виключено, 12 відкладено за погодженням власника. Не вважати останні прочитаними.
- [ESP32](research/MASTER_REVIEW_ESP32_SCOPE_UK.md): 3 релевантні документи, 5 виключено. Архівна міграція 178 файлів не дорівнює 178 документам.

## 16. Доповнення до каталогу та межі доказів
| ID | Відоме зі штатного Raise або зовнішнього джерела | Межа |
|---|---|---|
|086|арифметика modulo65536(7744−10*raw), selector1 correction8192|фізичні одиниці невідомі|
|39E|D2 bit7 fallback reverse до433|не переносити GH автоматично|
|3F0|штатний запит service, запис200004F0|не INFO|
|3F3|UART31 staging|семантика часткова|
|43E|D4 bits4/5/2/3 -> flags7/6/5/4; bit3 OR D4.0/D5.7; bit2 D4.1|не всі фізичні назви відомі|
|445|UART33/32, F(0)=FF else x−1|не БК команда|
|470|00/30/31/08, UART12|не MODE/PREV/NEXT|
|482/48B|маски налаштувань|фізичні назви не встановлені|
|480/489/49A|UART83 породжує CAN DLC8|не LCD|
|79D|D0 bit2 reverse candidate, PC13 gate|фізична полярність невідома|
|7FF|зареєстрований no-op|не телеметрія|
|423|Mazda6 GH speed/RPM/coolant|не BK|
|38A/3BA|PJCAN registered / shared climate|не підтверджено для BK|

400: FFFE unavailable; 270F у Raise capture не трактувати як достовірну витрату. 433 D2/D6 cabin/ambient кандидати, D2=08 постійний у BK evidence; не підміняти cabin значенням ambient. 420 D1 distance і D2 fuel scale не калібровані. 460 belt flags PJCAN D1 bits5/6 лише кандидати. 28F D4.7 change/content, не доведений DIS enable. 292 constant не команда з установленою семантикою.

## 17. Матриця доказів та стратегія Raise
| Факт | Статус |
|---|---|
|SimpleSoft перемикає штатний БК на цільовому авто|фізичний результат власника|
|Raise відтворює чотири 28F SimpleSoft, CLOCK працює|лог + фізичний результат|
|Короткий INFO Raise не перемикає БК при ON|фізичний результат|
|Окремий 50C і групування 292 вирішують проблему|спростовано для випробуваних варіантів|
|DIS ON окрема команда|не встановлено|
|PJCAN локальний mapper без401 gate|статичний доказ, перенесення не допомогло|
|ADC selector4 відповідає ladder BK|статична модель, не wiring proof|
|V0112 backup дві однакові копії|документована перевірка, restore не доведено|

Рішення: залишити V0113 stock-preserving базою; не починати з нуля. Розділити штатний DIS і Android пасивний БК. Для DIS пріоритет — зіставлення повного стану від wake до першого успішного короткого INFO, з точним deployed commit, 401/400 feedback та встановленням джерела кадрів. Не додавати невідомі CAN ID і не повторювати вже невдалі варіанти. Для Android — пасивні 201/400/420/433/265/285/2A0, raw + freshness, окремі профілі UART. Фізичний тест тільки після перевірки CI та одного визначеного нового фактора. Ця стратегія є рекомендацією, не новим фізичним результатом.
