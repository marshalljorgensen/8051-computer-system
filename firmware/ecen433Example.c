#include "ecen433Example.h"

__sfr __at(0x8E) AUXR;
__sfr __at (0xC9) T2MOD;
volatile uint8_t received_byte = 0;
volatile uint8_t received_flag = 0;
volatile uint8_t rflag = 0;
volatile uint8_t receivePar = 0;
uint8_t databits = 0;
uint8_t Par;
uint8_t transmit = 0;

void uart_init(void)
{
    // SCON = 0x50;
    // TMOD &= 0x0F;
    // TMOD |= 0x20;
    // PCON &= ~(1u<<7);
    // TH1 = 0xF3;
    // TL1 = 0xF3;
    // TR1 = 1;
    TI = 1;
    ES = 1;
    EA = 1;
}

// void ISR_receive(void) __interrupt (4){
//     if (RI){
//         received_byte = SBUF;
//         RI = 0;
//         received_flag = 1;
//     }
//     if(TI) TI = 0;
// }

void ISR_serial(void) __interrupt (4){
    if (RI == 1){
        received_byte = SBUF;
        receivePar = RB8;
        RI = 0;
        rflag = 1;
    }
    if(TI) TI = 0;
}

inline void iowrite8(uint8_t __xdata* map_address, uint8_t d) {
	IOM = 1;
	*map_address = d;
	IOM = 0;
}

inline uint8_t ioread8(uint8_t __xdata* map_address)
{
	uint8_t d;
	IOM = 1;
	d = *map_address;
	IOM = 0;
	return d;
}
inline uint8_t memread8(uint8_t __xdata* map_address)
{
	uint8_t d;
	IOM = 0;
	d = *map_address;
	return d;
}
inline void memwrite8(uint8_t __xdata* map_address, uint8_t d) {
	IOM = 0;
	*map_address = d;
}

void SevenSeg(uint8_t key){
	key &= 0x0F;
	delay(100);
    iowrite8(seg7_address, segconvert[key]);
	return;
}


void SevenSegInit(void){
	setCursor(0,0);
	LCD_string_write("Seven Segment Test");
		for (uint8_t i = 0; i < 16; i++) {
        iowrite8(seg7_address, segconvert[i]);
	    delay(100);}
	fillScreen();
	setCursor(0,0);
	LCD_string_write("Seven Segment Test \n Completed");
	delay(50);
	fillScreen();
	return;
}

// void rtcInit()
// {
// 	uint8_t mon_ctrl = __MON_E32K_SET__ | 0x04;
// 	uint8_t ctrl_a =  __CTRLA_PAB_SET__;
// 	uint8_t ctrl_b = (__CTRLB_TE_SET__ | __CTRLB_BME_SET__);
// 	iowrite8((uint8_t __xdata *)(__RTC_CTRL_A_REG__), ctrl_a); //no interrupt operation
// 	iowrite8((uint8_t __xdata *)(__RTC_CTRL_B_REG__), ctrl_b);
// 	iowrite8((uint8_t __xdata *)(__RTC_MONTH_REG__), mon_ctrl);
// 	iowrite8((uint8_t __xdata *)(__RTC_YEAR_REG__), 0x26); //Set year to 26 (we haven't set century, but you can the same way!
// 	iowrite8((uint8_t __xdata *)(__RTC_DATE_REG__), 0x27); //Set date to 21 (for march 21st)
// 	iowrite8((uint8_t __xdata *)(__RTC_HOURS_REG__), 0x16); //Hours is 00-23 so 12 is 12PM
// 	iowrite8((uint8_t __xdata *)(__RTC_MINUTES_REG__), 0x02); //Minutes 0-59
// 	iowrite8((uint8_t __xdata *)(__RTC_SECONDS_REG__), 0x00);
// }

uint8_t rtcBcdToAscii(uint8_t bcd)
{
	bcd = bcd & 0x0F;
	if (bcd < 10)
	{
		bcd = 0x30 + bcd;
	}
	return bcd;
}

uint8_t rtcAsciiToBcd(uint8_t ascii)
{
	if(ascii >= 0x30 && ascii < 0x3A)
	{
		ascii = ascii & 0x0F;
	}
	return ascii;
}

void rtcRegToLCD(uint8_t __xdata * reg, uint8_t mask)
{
	uint8_t rtcTemp,rtcCurrent;
	rtcCurrent = ioread8(reg);
	rtcCurrent = rtcCurrent & mask;	
	rtcTemp = rtcCurrent >> 4;
	*printval = rtcBcdToAscii(rtcTemp);
	writeChar(*printval);
	*printval = rtcBcdToAscii(rtcCurrent);
	writeChar(*printval);
}

void rtcPrint()
{
	uint8_t __xdata * ptr = (uint8_t __xdata *)(__RTC_MONTH_REG__);
	rtcRegToLCD(ptr, 0x1F);
	writeChar('/');
	ptr = (uint8_t __xdata *)(__RTC_DATE_REG__);
	rtcRegToLCD(ptr, 0x3F);
	writeChar('/');
	ptr = (uint8_t __xdata *)(__RTC_YEAR_REG__);
	rtcRegToLCD(ptr, 0xFF);
	writeChar(' ');
	ptr = (uint8_t __xdata *)(__RTC_HOURS_REG__);
	rtcRegToLCD(ptr, 0x3F);
	writeChar(':');
	ptr = (uint8_t __xdata *)(__RTC_MINUTES_REG__);
	rtcRegToLCD(ptr, 0x7F);
	writeChar(':');
	ptr = (uint8_t __xdata *)(__RTC_SECONDS_REG__);
	rtcRegToLCD(ptr,0x7F);
}

uint8_t WIFIkeyDecoder(uint8_t d)
{
    for (uint8_t i = 0; i < 16; i++){
        if (ascconvert[i] == d) return i;
    }
    return 0x10;
}

uint8_t WIFIKey(void)
{
    uint8_t d;
    if (received_flag == 1)
    {
        received_flag = 0;
        d = received_byte;
        return WIFIkeyDecoder(d);
    }

    return 0x10;
}

uint8_t keyDetect(void)
{
    uint8_t colloc, rowloc;
    uint8_t i, decode = 0x10;
    uint16_t x, y, size;

    *exitFlag = 0;
    decode = WIFIKey();
    if (rflag) {return 0x10;}
    if (decode != 0x10)
    {
        if (decode == 0x0E)
            *exitFlag = 1;
            SevenSeg(decode);
            return decode;
    }
    do
    {
        if (rflag) {return 0x10;}
        KEYPAD_PORT = 0xF0;
        colloc = KEYPAD_PORT & 0xF0;
        x = getCursorx();
        y = getCursory();
        size = getTextSize();

        setCursor(205, 222);
        setTextSize(1);
        rtcPrint();
        setCursor(x, y);
        setTextSize(size);
        decode = WIFIKey();
        if (decode != 0x10)
        {
            if (decode == 0x0E)
                *exitFlag = 1;
                SevenSeg(decode);
            return decode;
        }

    } while (colloc == 0xF0);
    KEYPAD_PORT = 0x0F;
    rowloc = KEYPAD_PORT & 0x0F;

    *button = colloc | rowloc;

    for (i = 0; i < 16; i++)
    {
        if (rawhex[i] == *button)
        {
            decode = i;
            break;
        }
    }

    uint8_t count = 0;
    while (rowloc != 0x0F && count <= 60)
    {
        KEYPAD_PORT = 0x0F;
        rowloc = KEYPAD_PORT;
        delay(20);
        count++;
    }

    if (count >= 60 && decode == 0x0E)
        *exitFlag = 1;
        SevenSeg(decode);
    return decode;
}

void keyDetectTranslate()
{
	uint8_t asc;
	uint8_t d = keyDetect();
	if(d != 0x10)
	{
			asc = ascconvert[d];
			writeChar(asc);
			SevenSeg(d);
	}
}
uint8_t keyDetectTranslateUART(void)
{
	uint8_t asc;
	uint8_t d = keyDetect();
	if(d != 0x10)
	{
			asc = ascconvert[d];
			SevenSeg(d);
            return asc;
	}
    return 0x10;
}

static char nibble_to_hex(uint8_t n)
{
    n &= 0x0F;
    if (n < 10)
        return (char)('0' + n);
    return (char)('A' + (n - 10));
}

static void LCD_hex8(uint8_t v)
{
    writeChar(nibble_to_hex((v >> 4) & 0x0F));
    writeChar(nibble_to_hex(v & 0x0F));
}

static void LCD_hex16(uint16_t v)
{
    writeChar(nibble_to_hex((v >> 12) & 0x0F));
    writeChar(nibble_to_hex((v >> 8) & 0x0F));
    writeChar(nibble_to_hex((v >> 4) & 0x0F));
    writeChar(nibble_to_hex(v & 0x0F));
}

static void LCD_hex32(uint32_t v)
{
    LCD_hex16((uint16_t)(v >> 16));
    LCD_hex16((uint16_t)(v & 0xFFFF));
}

void freeType() {
	uint8_t count = 0;
	uint8_t max = 0;
	uint8_t d = 0;
	uint8_t size = 3;
	uint16_t width = *((uint16_t __idata*)(0xCC));

	setTextSize(3);
	delay(20);
	setCursor(0,0);
	setTextColor(CYAN, BLACK);
	fillScreen();
	setCursor(0,0);
	LCD_string_write("Free Type: \n");
    setTextSize(2);
	max = width/(size*5);
	while(!(*exitFlag)){
		if (count >= max) {
			writeChar('\n');
			count = 0;
		}
		else{
			keyDetectTranslate();
		}
		count++;
	}
	*exitFlag = 0;
	
}
uint8_t keyGet(void)
{
    uint8_t d;
    do {
        d = keyDetect();
    } while(d == 0x10);

    return d;
}
uint8_t KeyDetectHex8(void)
{
    uint8_t value = 0;
    uint8_t d;



    for(uint8_t i = 0; i < 2; i++)
    {
        d = keyGet();
        writeChar(ascconvert[d]);
        SevenSeg(d);

        value = (value << 4) | (d & 0x0F);
    }
    return value;
}
uint16_t KeyDetectHex16(void)
{
    uint16_t value = 0;
    uint8_t d;

    setTextSize(2);
    for(uint8_t i = 0; i < 4; i++)
    {
        d = keyGet();
        writeChar(ascconvert[d]);
        SevenSeg(d);

        value = (value << 4) | (d & 0x0F);
    }
    return value;
}
void ramcheck(){
	uint8_t inv;
	volatile __xdata uint8_t *xdata_pointer;
	IOM = MEM;
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Enter RAM Check Value:\n");
    uint8_t val = KeyDetectHex8();
    inv = (uint8_t)~val;

	fillScreen();
	setCursor(0, 0);
	LCD_string_write("RAM Check...");

    for (ramops->source = 0x0000u; ; ramops->source++)
    {
		xdata_pointer = (volatile __xdata uint8_t *)ramops->source;
		*xdata_pointer = val;
		delay(.1);
        if (*xdata_pointer != val) {
			fillScreen();
			setCursor(0, 0);
			LCD_string_write("Ram Check Fail\nAddress: "); 
            LCD_hex16(ramops->source);
			delay(20);
			return;
		    }
        *xdata_pointer = inv;
		delay(.1);
        if (*xdata_pointer != inv) {
			fillScreen();
			setCursor(0, 0);
			LCD_string_write("Ram Check Fail\nAddress: "); 
            LCD_hex16(ramops->source);
			delay(20);
			return;
		    }

        if (ramops->source >= 0xFFFFu) break;
    }
	fillScreen();
	setCursor(0, 0);
	LCD_string_write("RAM Check Passed!\n");
	LCD_string_write("To Exit, Press Key");
    setTextSize(2);
	keyDetectTranslate();
    return;
}
static void memDump(void){
    uint16_t i = 0;
    ramops->data = 0;
	uint8_t d = 0;
    uint16_t pageOffset = 0;
    uint8_t ui = 0;

	fillScreen();
	setCursor(0, 0);
	LCD_string_write("Memory Dump Size Options:\n");
	LCD_string_write("1. Byte\n");
	LCD_string_write("2. Word\n");
	LCD_string_write("3. Double Word\n");
	while(d == 0)
	{
		d = keyDetect();
	}
	switch (d)
	{
            case 1:{

            uint16_t i = 0;
            uint16_t pageOffset = 0;
            uint8_t ui = 0;
            uint8_t p;

            fillScreen();
            setCursor(0,0);
            LCD_string_write("Byte Dump\nStart Address:\n");
            ramops->source = KeyDetectHex16();

            fillScreen();
            setCursor(0,0);
            LCD_string_write("Dump Size:\n");
            ramops->size = KeyDetectHex16();

            while (1) {

                fillScreen();
                setCursor(0,0);
                setTextSize(2);

                LCD_string_write("Start Address:\n");
                LCD_hex16(ramops->source + pageOffset);
                LCD_string_write("\n");

                ui = 0;
                for(i = pageOffset; i < ramops->size; i++){

                    uint8_t data = memread8((volatile uint8_t __xdata *)(ramops->source + i));

                    LCD_string_write("A: ");
                    LCD_hex16(ramops->source + i);
                    LCD_string_write(" D: ");
                    LCD_hex8(data);
                    LCD_string_write("\n");

                    ui++;

                    if (ui == 8) break;  
                }

                LCD_string_write("\n");

                uint8_t hasPrev = (pageOffset >= 8);
                uint8_t hasNext = (pageOffset + 8 < ramops->size);

                if (hasPrev) LCD_string_write("0:Prev ");
                LCD_string_write("E:Exit ");
                if (hasNext) LCD_string_write("1:Next");

                p = keyDetect();

                switch(p) {
                    case 0x0E:
                        return;

                    case 0x01:
                        if (hasNext) pageOffset += 8;
                        break;

                    case 0x00:
                        if (hasPrev) pageOffset -= 8;
                        break;

                    default:
                        break; // ignore noise, don't block loop
                    }

        }}
            case 2:{
                uint16_t i = 0;
                uint16_t pageOffset = 0;
                uint8_t ui = 0;
                uint8_t p;
                fillScreen();
                setCursor(0,0);
                LCD_string_write("Word Dump\nStart Address:\n");
                ramops->source = KeyDetectHex16();
                fillScreen();
                setCursor(0,0);
                LCD_string_write("Dump Size (bytes):\n");
                ramops->size = KeyDetectHex16();
                while (1) {
                    fillScreen();
                    setCursor(0,0);
                    setTextSize(2);
                    LCD_string_write("Start Address:\n");
                    LCD_hex16(ramops->source + pageOffset);
                    LCD_string_write("\n");
                    ui = 0;
                    for(i = pageOffset; i < ramops->size; i += 2){
                        uint16_t data =
                            ((uint16_t)memread8((volatile uint8_t __xdata *)(ramops->source + i))) |
                            ((uint16_t)memread8((volatile uint8_t __xdata *)(ramops->source + i + 1)) << 8);
                        LCD_string_write("A: ");
                        LCD_hex16(ramops->source + i);
                        LCD_string_write(" D: ");
                        LCD_hex16(data);
                        LCD_string_write("\n");
                        ui++;
                    if (ui == 8) break;
                    }
                    LCD_string_write("\n");
                    uint8_t hasPrev = (pageOffset >= 16);
                    uint8_t hasNext = (pageOffset + 16 < ramops->size);
                    if (hasPrev) LCD_string_write("0:Prev ");
                    LCD_string_write("E:Exit ");
                    if (hasNext) LCD_string_write("1:Next");
                    p = keyDetect();
                    switch(p) {
                        case 0x0E:
                            return;
                        case 0x01:
                            if (hasNext) pageOffset += 16;
                            break;
                        case 0x00:
                            if (hasPrev) pageOffset -= 16;
                            break;
                        default:
                            break;
                    }
                }
            }
            case 3:{
                uint16_t i = 0;
                uint16_t pageOffset = 0;
                uint8_t ui = 0;
                uint8_t p;
                fillScreen();
                setCursor(0,0);
                setTextSize(3);
                LCD_string_write("Double Word Dump\nStart Address:\n");
                setTextSize(2);
                ramops->source = KeyDetectHex16();
                fillScreen();
                setCursor(0,0);
                LCD_string_write("Dump Size (bytes):\n");
                ramops->size = KeyDetectHex16();
                while (1) {
                    fillScreen();
                    setCursor(0,0);
                    setTextSize(2);
                    LCD_string_write("Start Address:\n");
                    LCD_hex16(ramops->source + pageOffset);
                    LCD_string_write("\n");
                    ui = 0;
                    for(i = pageOffset; i < ramops->size; i += 4){
                        uint32_t data =
                            ((uint32_t)memread8((volatile uint8_t __xdata *)(ramops->source + i))) |
                            ((uint32_t)memread8((volatile uint8_t __xdata *)(ramops->source + i + 1)) << 8)  |
                            ((uint32_t)memread8((volatile uint8_t __xdata *)(ramops->source + i + 2)) << 16) |
                            ((uint32_t)memread8((volatile uint8_t __xdata *)(ramops->source + i + 3)) << 24);
                        LCD_string_write("A: ");
                        LCD_hex16(ramops->source + i);
                        LCD_string_write(" D: ");
                        LCD_hex16((uint16_t)(data >> 16));
                        LCD_hex16((uint16_t)(data & 0xFFFF));
                        LCD_string_write("\n");
                        ui++;
                        if (ui == 8) break;
                    }
                    LCD_string_write("\n");
                    uint8_t hasPrev = (pageOffset >= 32);
                    uint8_t hasNext = (pageOffset + 32 < ramops->size);
                    if (hasPrev) LCD_string_write("0:Prev ");
                    LCD_string_write("E:Exit ");
                    if (hasNext) LCD_string_write("1:Next");
                    p = keyDetect();
                    switch(p) {
                        case 0x0E:
                            return;
                        case 0x01:
                            if (hasNext) pageOffset += 32;
                            break;
                        case 0x00:
                            if (hasPrev) pageOffset -= 32;
                            break;
                        default:
                            break;
                    }
                }
            }}}
static void memMove(void)
{
    uint16_t i;
    uint8_t b;

    // Get source
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Source:\n");
    ramops->source = KeyDetectHex16();

    // Get destination
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Destination:\n");
    ramops->dest = KeyDetectHex16();

    // Get size
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Size:\n");
    ramops->size = KeyDetectHex16();

    // Validate size
    if (ramops->size == 0)
    {
        fillScreen();
        setCursor(0, 0);
        LCD_string_write("Size cannot be 0");
        keyDetectTranslate();
        return;
    }

    uint16_t lastSource = (uint16_t)ramops->source + ramops->size - 1;
    uint16_t lastDest   = (uint16_t)ramops->dest + ramops->size - 1;

    // Status
    fillScreen();
    setCursor(0, 0);
    LCD_string_write("Moving...\n");

    // Overlap handling (VERY IMPORTANT — you kept this, good)
    if (ramops->dest > ramops->source && ramops->dest < (ramops->source + ramops->size))
    {
        // copy backwards
        for (i = ramops->size; i > 0; i--)
        {
            b = memread8((volatile uint8_t __xdata *)(ramops->source + (i - 1)));
            memwrite8((volatile uint8_t __xdata *)(ramops->dest + (i - 1)), b);
        }
    }
    else
    {
        for (i = 0; i < ramops->size; i++)
        {
            b = memread8((volatile uint8_t __xdata *)(ramops->source + i));
            memwrite8((volatile uint8_t __xdata *)(ramops->dest + i), b);
        }
    }

    // Done
    fillScreen();
    setCursor(0, 0);
    LCD_string_write("Move Done\n");
    LCD_string_write("Press key...");
    keyDetectTranslate();
}
static void memEdit(void)
{
    uint8_t b, newVal, hi, lo;
    uint8_t d;

    // Get address
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Address\n");
    ramops->source = KeyDetectHex16();

    while (1)
    {
        // Read current value
        b = memread8((volatile uint8_t __xdata *)ramops->source);

        fillScreen();
        setCursor(0,0);
        LCD_string_write("Address: ");
        LCD_hex16(ramops->source);

        LCD_string_write("\nData: ");
        LCD_hex8(b);

        LCD_string_write("\nNew Value: ");

        while (1)
        {
            d = keyGet();

            if (d < 16)
            {
                hi = d & 0x0F;
                writeChar(ascconvert[d]);
                break;
            }
        }

        while (1)
        {
            d = keyGet();

            if (d < 16)
            {
                lo = d & 0x0F;
                writeChar(ascconvert[d]);
                break;
            }
        }

        // Combine
        newVal = (hi << 4) | lo;

        // Write to memory
        memwrite8((volatile uint8_t __xdata *)ramops->source, newVal);

        // Confirmation
        LCD_string_write("\nSaved!\n0: Next Address\nE: Exit");

        // Wait for next action
        while (1)
        {
            d = keyGet();

            if (d == 0x0E) return;   // Exit

            if (d == 0x00)           // '0' key → next address
            {
                if (ramops->source == 0xFFFF)
                {
                    fillScreen();
                    setCursor(0,0);
                    LCD_string_write("At top address");
                    keyDetectTranslate();
                    return;
                }

                ramops->source++;
                break;
            }
        }
    }
}
static void memFind(void)
{
    uint16_t start;
    uint16_t i;
    uint8_t value;
    uint16_t pageOffset = 0;
    uint16_t matchCount = 0;
    uint8_t p;

    // --- Inputs ---
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Start Address:\n");
    start = KeyDetectHex16();
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Size:\n");
    ramops->size = KeyDetectHex16();
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Value:\n");
    value = KeyDetectHex8();
    if (ramops->size == 0) return;

    // --- Range check ---
    if (start + ramops->size < start)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("Range overflow");
        keyDetect();
        return;
    }

    // ---------- First Pass: Count ----------
    fillScreen();
    setCursor(0,0);
    setTextSize(2);
    LCD_string_write("Searching...\n");
    for (i = 0; i < ramops->size; i++)
    {
        if (memread8((volatile uint8_t __xdata *)(start + i)) == value)
            matchCount++;
    }
    if (matchCount == 0)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("Not Found");
        keyDetect();
        return;
    }

    // ---------- Paging ----------
    while (1)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("Found: ");
        LCD_hex16(matchCount);
        LCD_string_write("\n");

        uint8_t ui = 0;
        uint16_t matchIndex = 0;
        for (i = 0; i < ramops->size; i++)
        {
            if (memread8((volatile uint8_t __xdata *)(start + i)) == value)
            {
                if (matchIndex >= pageOffset)
                {
                    LCD_string_write("A: ");
                    LCD_hex16(start + i);
                    LCD_string_write("\n");
                    ui++;
                    if (ui == 8) break;
                }
                matchIndex++;
            }
        }

        LCD_string_write("\n");
        uint8_t hasPrev = (pageOffset >= 8);
        uint8_t hasNext = (pageOffset + 8 < matchCount);
        if (hasPrev) LCD_string_write("0:Prev ");
        LCD_string_write("E:Exit ");
        if (hasNext) LCD_string_write("1:Next");

        p = keyDetect();
        switch(p)
        {
            case 0x0E:
                return;
            case 0x01:
                if (hasNext) pageOffset += 8;
                break;
            case 0x00:
                if (hasPrev) pageOffset -= 8;
                break;
            default:
                break;
        }
    }
}
static void memCount(void)
{
    uint16_t start;
    uint16_t matchCount = 0;
    uint16_t pageOffset = 0;
    uint8_t p;
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Start:\n");
    start = KeyDetectHex16();
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Size:\n");
    ramops->size = KeyDetectHex16();
    fillScreen();
    setCursor(0,0);
    LCD_string_write("Value:\n");
    ramops->data = KeyDetectHex8();
    if (ramops->size == 0u) return;
    if (start + ramops->size < start)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("Range overflow");
        keyDetect();
        return;
    }
    fillScreen();
    setCursor(0,0);
    setTextSize(2);
    LCD_string_write("Searching...\n");
    for (ramops->source = 0; ramops->source < ramops->size; ramops->source++)
    {
        if (memread8((volatile uint8_t __xdata *)(start + ramops->source)) == ramops->data)
            matchCount++;
    }
    if (matchCount == 0)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("No matches\nfound.\n");
        keyDetect();
        return;
    }
    while (1)
    {
        fillScreen();
        setCursor(0,0);
        setTextSize(2);
        LCD_string_write("Found: ");
        LCD_hex16(matchCount);
        LCD_string_write("  Value: ");
        LCD_hex8(ramops->data);
        LCD_string_write("\n");
        uint8_t ui = 0;
        uint16_t matchIndex = 0;
        for (ramops->source = 0; ramops->source < ramops->size; ramops->source++)
        {
            if (memread8((volatile uint8_t __xdata *)(start + ramops->source)) == ramops->data)
            {
                if (matchIndex >= pageOffset)
                {
                    LCD_string_write("A: ");
                    LCD_hex16(start + ramops->source);
                    LCD_string_write("\n");
                    ui++;
                    if (ui == 8) break;
                }
                matchIndex++;
            }
        }
        LCD_string_write("\n");
        uint8_t hasPrev = (pageOffset >= 8);
        uint8_t hasNext = (pageOffset + 8 < matchCount);
        if (hasPrev) LCD_string_write("0:Prev ");
        LCD_string_write("E:Exit ");
        if (hasNext) LCD_string_write("1:Next");
        p = keyDetect();
        switch(p)
        {
            case 0x0E:
                return;
            case 0x01:
                if (hasNext) pageOffset += 8;
                break;
            case 0x00:
                if (hasPrev) pageOffset -= 8;
                break;
            default:
                break;
        }
    }
}

static void Window(){
    fillScreen();
    setCursor(0,0);
    setTextSize(3);
    LCD_string_write("UART Window:\n");
    setTextSize(2);
    ramops->dataT = 0;
    __bit parity_temp;
    while(1){
         transmit = keyDetectTranslateUART();
        if (rflag){
            rflag = 0;
            if (databits == 7) {received_byte = received_byte & 0x7F;}
            ACC = received_byte;
            parity_temp = P;
            if (Par == 1) {
                if (parity_temp == receivePar) {LCD_string_write("Rx: "); writeChar(received_byte); LCD_string_write(" ");}
                else if (parity_temp != receivePar) {LCD_string_write("ERR");}
                receivePar = 0; received_byte = 0;
            }
            else if (Par == 2) {
                if (parity_temp != receivePar) {LCD_string_write("Rx: "); writeChar(received_byte); LCD_string_write(" ");}
                else if (parity_temp == receivePar) {LCD_string_write("Rx: ERR ");}
                receivePar = 0; received_byte = 0;
            }
            else if (Par == 0) {
                LCD_string_write("Rx: "); writeChar(received_byte); LCD_string_write(" ");
                receivePar = 0; received_byte = 0;
            }
            ramops->dataT = ramops->dataT + 1;
            if (ramops->dataT == 2) {LCD_string_write("\n"); ramops->dataT = 0;}
        }
        if (transmit != 0x10){
    if (databits == 7){
        transmit = transmit & 0x7F;
    }
    else if (databits != 8){fillScreen(); setCursor(0,0); LCD_string_write("Error!"); delay(500); return;}
    
    ACC = transmit;
    parity_temp = P;
    if (Par == 1){
        if (parity_temp == 0) {TB8 = 0;}
        else if (parity_temp == 1) {TB8 = 1;}
        LCD_string_write("Tx: "); writeChar(transmit); LCD_string_write(" ");
    }
    else if (Par == 2){
        if (parity_temp == 0) {TB8 = 1;}
        else if (parity_temp == 1) {TB8 = 0;}
        LCD_string_write("Tx: "); writeChar(transmit); LCD_string_write(" ");
    }
    else if (Par == 0) {
        TB8 = 1;
        LCD_string_write("Tx: "); writeChar(transmit); LCD_string_write(" ");
        if (databits == 7) {transmit = transmit | 0x80;}
    }
    TI = 0;
    SBUF = transmit;
    transmit = 0;
    TI = 0;
    TB8 = 0;
    ramops->dataT = ramops->dataT + 1;
    if (ramops->dataT == 2) {LCD_string_write("\n"); ramops->dataT = 0;}
        }
    }
}

static void Parity(){
    fillScreen();
    setCursor(0,0);
    setTextSize(3);
    LCD_string_write("Select Parity Bit:\n");
    setTextSize(2);
    LCD_string_write("1. None\n");
    LCD_string_write("2. Even\n");
    LCD_string_write("3. Odd\n");
    uint8_t d = 0;
    while ((d = keyDetect()) == 0x10);
    switch(d)
    {
        case 1:
            SCON = 0xD0;
            Par = 0;
            Window();
            break;
        case 2:
            SCON = 0xD0;
            Par = 1;
            Window();
            break;
        case 3:
            SCON = 0xD0;
            Par = 2;
            Window();
            break;
        default:
            break;
    }
}
static void Bitselection(void){
    fillScreen();
    setCursor(0,0);
    setTextSize(3);
    LCD_string_write("Select # Data Bits:\n");
    setTextSize(2);
    LCD_string_write("1. 7\n");
    LCD_string_write("2. 8\n");
    uint8_t d = 0;
    while ((d = keyDetect()) == 0x10);
    switch(d)
    {
        case 1:
            databits = 7;
            Parity();
            break;
        case 2:
            databits = 8;
            Parity();
            break;
        default:
            break;
    }
}
static void UART(void){
    SCON = 0x50;
    PCON |= 0x80;
    T2CON = 0x34;
    T2MOD = 0x00;
    TI = 1;
    fillScreen();
    setCursor(0,0);
    setTextSize(3);
    LCD_string_write("Select Baud Rate:\n");
    setTextSize(2);
    LCD_string_write("1. 1,200\n");
    LCD_string_write("2. 2,400\n");
    LCD_string_write("3. 4,800\n");
    LCD_string_write("4. 9,600\n");
    LCD_string_write("5. 19,200\n");
    uint8_t d = 0;
    while ((d = keyDetect()) == 0x10);
    switch(d)
    {
        case 1:
            RCAP2H = 0xFD;
            RCAP2L = 0x8F;
            TH2 = 0xFD;
            TL2 = 0x8F;
            Bitselection();
            break;
        case 2:
            RCAP2H = 0xFE;
            RCAP2L = 0xC8;
            TH2 = 0xFE;
            TL2 = 0xC8;
            Bitselection();
            break;
        case 3:
            RCAP2H = 0xFF;
            RCAP2L = 0x64;
            TH2 = 0xFF;
            TL2 = 0x64;
            Bitselection();
            break;
        case 4:
            RCAP2H = 0xFF;
            RCAP2L = 0xB2;
            TH2 = 0xFF;
            TL2 = 0xB2;
            Bitselection();
            break;
        case 5:
            RCAP2H = 0xFF;
            RCAP2L = 0xD9;
            TH2 = 0xFF;
            TL2 = 0xD9;
            Bitselection();
            break;
        default:
            break;
    }
}
void Menu(){
	fillScreen();
	setCursor(0,0);
    setTextSize(3);
	LCD_string_write("Marshall Jorgensen\nECEN333: \n");
    setTextSize(2);
	LCD_string_write("1. Free Type\n");
	LCD_string_write("2. RAM Check\n");
	LCD_string_write("3. Memory Dump\n");
	LCD_string_write("4. Memory Move\n");
	LCD_string_write("5. Memory Edit\n");
	LCD_string_write("6. Memory Find\n");
	LCD_string_write("7. Memory Count\n");
	LCD_string_write("8. UART\n");
	uint8_t d = 0;
	while(d == 0)
	{
		d = keyDetect();
	}
	switch(d)
	{
		case 1:
			freeType();
			break;
		case 2:
			ramcheck();
			break;
		case 3:
			memDump();
			break;
		case 4:
			memMove();
			break;
		case 5:
			memEdit();
			break;
		case 6:
			memFind();
			break;
		case 7:
			memCount();
			break;
		case 8:
			UART();
			break;
		default:
			break;
	}
}




void main (void) {
    uart_init();
	AUXR = 0x02;
	CD = CMD;
	IOM = IO;
	*exitFlag = 0;
	tftLcdInit();
    writeSomeLines();
	SevenSegInit();
	while(1) {
	Menu();
	}
}
