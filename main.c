/*******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for the USB HID code example application
*              using emUSB device stack for ModusToolbox.
*
* Related Document: See README.md
*
*
*******************************************************************************
* (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "cy_retarget_io.h"
#include "mtb_hal.h"
#include "USB.h"
#include "USB_HID.h"


/*******************************************************************************
* Macros
*******************************************************************************/
/* Vendor ID for Infineon Technologies */
#define VENDOR_ID               (0x058B)

/* Product ID for HID mouse device */
#define PRODUCT_ID              (0x027B)

/* USB configuration and writing delay definitions */
#define USB_CONFIG_DELAY_MS     (50u)
#define USB_WRITE_DELAY_MS      (10u)

/* HID mouse specific definitions */
#define MOUSE_STEP_SIZE_PLUS    ((int8_t) (20))
#define MOUSE_STEP_SIZE_MINUS   ((int8_t) (-20))
#define CURSOR_STEP_POS         (1u)
#define CURSOR_DELAY            (128u)
#define MOUSE_DATA_LEN          (3u)

/*******************************************************************************
 *       Information that are used during enumeration
*******************************************************************************/
static const USB_DEVICE_INFO device_info = 
{
    VENDOR_ID,                              /* VendorId */
    PRODUCT_ID,                             /* ProductId */
    "Infineon Technologies",                /* VendorName */
    "HID mouse sample",                     /* ProductName */
    "12345678"                              /* SerialNumber */
};

/*******************************************************************************
* usb_hid_report
*  This report is generated according to HID spec and
*  HID Usage Tables specifications.
*******************************************************************************/
const U8 usb_hid_report[] = 
{
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_GENERIC_DESKTOP,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_MOUSE,
    USB_HID_MAIN_COLLECTION + 1,        USB_HID_COLLECTION_APPLICATION,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_POINTER,
    USB_HID_MAIN_COLLECTION + 1,        USB_HID_COLLECTION_PHYSICAL,
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_BUTTON,
    USB_HID_LOCAL_USAGE_MINIMUM + 1,    1,
    USB_HID_LOCAL_USAGE_MAXIMUM + 1,    3,
    USB_HID_GLOBAL_LOGICAL_MINIMUM + 1, 0,
    USB_HID_GLOBAL_LOGICAL_MAXIMUM + 1, 1,
    USB_HID_GLOBAL_REPORT_COUNT + 1,    3,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     1,
    USB_HID_MAIN_INPUT + 1,             USB_HID_VARIABLE,  /* 3 button bits */ 
    USB_HID_GLOBAL_REPORT_COUNT + 1,    1,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     5,
    USB_HID_MAIN_INPUT + 1,             USB_HID_CONSTANT,  /* 5 bit padding */ 
    USB_HID_GLOBAL_USAGE_PAGE + 1,      USB_HID_USAGE_PAGE_GENERIC_DESKTOP,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_X,
    USB_HID_LOCAL_USAGE + 1,            USB_HID_USAGE_Y,
    USB_HID_GLOBAL_LOGICAL_MINIMUM + 1, 129,
    USB_HID_GLOBAL_LOGICAL_MAXIMUM + 1, 127,
    USB_HID_GLOBAL_REPORT_SIZE + 1,     8,
    USB_HID_GLOBAL_REPORT_COUNT + 1,    2,
    USB_HID_MAIN_INPUT + 1,             (USB_HID_VARIABLE | USB_HID_RELATIVE),
    USB_HID_MAIN_ENDCOLLECTION,
    USB_HID_MAIN_ENDCOLLECTION
};

/*******************************************************************************
* Global Variables
*******************************************************************************/
/* For the Retarget-IO (Debug UART) usage */
static cy_stc_scb_uart_context_t  DEBUG_UART_context;   /* Debug UART context */
static mtb_hal_uart_t DEBUG_UART_hal_obj;               /* Debug UART HAL object */

/* USB HID handle */
static USB_HID_HANDLE usb_hid_context;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
/* Add HID mouse class to USB stack */
static void usb_add_hid(void);


/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for CPU. 
*  1. It initializes the USB Device block and enumerates as a HID mouse device.
*  2. It moves the cursor from left to right and vice-versa indefinitely.
*
* Parameters:
*  void
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;
    uint32_t counter = 0;
    int8_t mouse_data[MOUSE_DATA_LEN];

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize the debug UART */
    result = Cy_SCB_UART_Init(DEBUG_UART_HW, &DEBUG_UART_config, &DEBUG_UART_context);
    /* UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
    Cy_SCB_UART_Enable(DEBUG_UART_HW);

    /* Setup the HAL UART */
    result = mtb_hal_uart_setup(&DEBUG_UART_hal_obj, &DEBUG_UART_hal_config, &DEBUG_UART_context, NULL);
    /* HAL UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize retarget-io to use the debug UART port */
    result = cy_retarget_io_init(&DEBUG_UART_hal_obj);
    /* retarget-io init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    printf("\x1b[2J\x1b[;H");
    printf("********************************************************************************\r\n");
    printf("emUSB Device: HID mouse application\r\n");
    printf("********************************************************************************\r\n");

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize the emUSB device stack */
    USBD_Init();

    /* Initialize the endpoint for HID class */
    usb_add_hid();

    /* Set the device info for enumeration*/
    USBD_SetDeviceInfo(&device_info);

    /* Start the USB stack*/
    USBD_Start();

    /* Turning the LED on to indicate device is active */
    Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, CYBSP_LED_STATE_ON);

    for (;;)
    {
         /* Wait for configuration */ 
        while (USB_STAT_CONFIGURED != (USBD_GetState() & (USB_STAT_CONFIGURED | USB_STAT_SUSPENDED))) 
        {
            Cy_SysLib_Delay(USB_CONFIG_DELAY_MS);
        }
        
        counter++;

        memset(mouse_data, 0, MOUSE_DATA_LEN);
      
        if(0 == (counter % CURSOR_DELAY))
        {
            /* Shift left*/
            mouse_data[CURSOR_STEP_POS] = MOUSE_STEP_SIZE_PLUS;
        }

        if(0 == (counter % (2*CURSOR_DELAY)))
        {
            /* Shift right*/
            mouse_data[CURSOR_STEP_POS] = MOUSE_STEP_SIZE_MINUS;  
        }

        /* Write data to host*/
        USBD_HID_Write(usb_hid_context, &mouse_data[0], MOUSE_DATA_LEN, 0);
      
        Cy_SysLib_Delay(USB_WRITE_DELAY_MS);
    }
}

/*******************************************************************************
* Function Name: usb_add_hid 
*********************************************************************************    
* Summary
*  Add HID mouse class to USB stack
*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
static void usb_add_hid(void)
{
    USB_HID_INIT_DATA init_data;
    USB_ADD_EP_INFO   ep_int_in;

    memset(&init_data, 0, sizeof(init_data));
    memset(&ep_int_in, 0, sizeof(ep_int_in));

    /* Flags not used */
    ep_int_in.Flags           = 0;
    /* IN direction (Device to Host) */
    ep_int_in.InDir           = USB_DIR_IN;
    /* Interval of 8 ms (125 us * 64) */
    ep_int_in.Interval        = 64;
    /* Maximum packet size (64 for Interrupt) */
    ep_int_in.MaxPacketSize   = USB_FS_INT_MAX_PACKET_SIZE;
    /* Endpoint type - Interrupt */ 
    ep_int_in.TransferType    = USB_TRANSFER_TYPE_INT;

    init_data.EPIn = USBD_AddEPEx(&ep_int_in, NULL, 0);
    init_data.pReport = usb_hid_report;
    init_data.NumBytesReport = sizeof(usb_hid_report);
    usb_hid_context = USBD_HID_Add(&init_data);
}

/* [] END OF FILE */
