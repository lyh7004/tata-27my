#ifndef SHARED_H
#define SHARED_H

// 服务器物理接收地址 (1:1)
// server listens for physical (1:1) messages on this CAN ID
//#define SRV_PHYS_RECV_ID    0x701
#define SRV_PHYS_RECV_ID	0x18DA66F9

// 服务器功能接收地址 (1:n)
// server listens for functional (1:n) messages on this CAN ID
//#define SRV_FUNC_RECV_ID 0x701
#define SRV_FUNC_RECV_ID	0x18DA66F9

// 服务器响应地址
// server responds on this CAN ID
//#define SRV_SEND_ID         0x700
#define SRV_SEND_ID		0x18DAF966

#define CLIENT_PHYS_SEND_ID SRV_PHYS_RECV_ID
#define CLIENT_FUNC_SEND_ID SRV_FUNC_RECV_ID
#define CLIENT_RECV_ID SRV_SEND_ID

#define CLIENT_DEFAULT_P2_MS 150
#define CLIENT_DEFAULT_P2_STAR_MS 1500
#define SERVER_DEFAULT_P2_MS 25
#define SERVER_DEFAULT_P2_STAR_MS 2000
#define SERVER_DEFAULT_S3_MS 5000

#define DID_PART_NO	   0xF187
#define DID_SW_VERSION 0xF189
#define DID_WRITE_DATA 0xF18D

#define DID_EOL_READ   0xF18D

#define DID_0x0001_LEN 1U
#define DID_0xF187_LEN 10U	// ASCII 10byte "1855700300"(500kBPS), "1855700310"(250kBPS)
#define DID_0xF189_LEN 3U	// ASCII 3byte "1.0"
#define DID_0xF18D_LEN 2U	// 0x01(0x02), ASCII 1byte '0', '1'

#define RESET_TYPE_EXIT 4U
#define RESET_TYPE_BOOTSWAP 7U

#define SERVER_MODE_UNKNOW 0U
#define SERVER_MODE_APPLICATION 1U
#define SERVER_MODE_BOOTLOADER 2U

#endif
