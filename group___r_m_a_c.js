var group___r_m_a_c =
[
    [ "rmac_queue_info_t", "group___r_m_a_c.html#structrmac__queue__info__t", [
      [ "queue_cfg", "group___r_m_a_c.html#aa4b6ad9851f1581ea2053f57564c3d58", null ],
      [ "index", "group___r_m_a_c.html#ad95d6d2ef36ef5ccddd49fd9a01d3f67", null ]
    ] ],
    [ "rmac_write_cfg_t", "group___r_m_a_c.html#structrmac__write__cfg__t", [
      [ "tx_timestamp_enable", "group___r_m_a_c.html#a66c8e2efbcabe6a2b1531ac492dbd79d", null ]
    ] ],
    [ "rmac_timestamp_t", "group___r_m_a_c.html#structrmac__timestamp__t", [
      [ "sec_upper", "group___r_m_a_c.html#a6390db8b548fc01849125ac1839ae104", null ],
      [ "sec_lower", "group___r_m_a_c.html#ad3491b666cd91d0ce4e02eea3e73a6a5", null ],
      [ "ns", "group___r_m_a_c.html#a4e8c6634f2fd186c66df32aac4f04643", null ]
    ] ],
    [ "rmac_buffer_node_t", "group___r_m_a_c.html#structrmac__buffer__node__t", [
      [ "p_buffer", "group___r_m_a_c.html#ab55e48446deb007f3a5db6114c94a51c", null ],
      [ "size", "group___r_m_a_c.html#a44751b4bbabebac710d0ddaf2c42b7ea", null ],
      [ "queue_index", "group___r_m_a_c.html#aef0aefba1c9313dbd7100de76a6487cf", null ],
      [ "rx_port", "group___r_m_a_c.html#a9c3a4e093cfc5ff869d7ebd429dfd9dc", null ],
      [ "request_tx_ddfw", "group___r_m_a_c.html#a4c44ad487f37ce8dbbc469cd1aff5046", null ],
      [ "tx_port", "group___r_m_a_c.html#a90f445f16ec1124537201edefffbaeba", null ],
      [ "p_next", "group___r_m_a_c.html#a9d5b9be10ad7680c275e3e7e678f34af", null ]
    ] ],
    [ "rmac_buffer_queue_t", "group___r_m_a_c.html#structrmac__buffer__queue__t", [
      [ "p_head", "group___r_m_a_c.html#af1f4bde37e4ef413d2d474966ec02fff", null ],
      [ "p_tail", "group___r_m_a_c.html#a53b998aff2362c5acefd599542ae4058", null ]
    ] ],
    [ "rmac_instance_ctrl_t", "group___r_m_a_c.html#structrmac__instance__ctrl__t", [
      [ "read_queue_index", "group___r_m_a_c.html#ac6d305c4fb973e8d588cee2ffc5877cb", null ],
      [ "rx_running_queue_index", "group___r_m_a_c.html#a419c1c2863415c2180aebb8ec9b532ca", null ],
      [ "rx_completed_buffer_queue", "group___r_m_a_c.html#a660f0ff6bc4c0f61d8edd418689a72ab", null ],
      [ "rx_unreleased_buffer_queue", "group___r_m_a_c.html#a9d20fb353aed63f1049227cb77fd303b", null ],
      [ "rx_empty_buffer_queue", "group___r_m_a_c.html#afa3b54ab37e3256284245f8e20a0e83b", null ],
      [ "rx_initialized_buffer_num", "group___r_m_a_c.html#a95bf35ad94b1a9f89434647085f5f9c1", null ],
      [ "rx_descriptor_queue_changed", "group___r_m_a_c.html#a864757494a0e87530136b33d7b92047a", null ],
      [ "next_isr_read_descriptor_index", "group___r_m_a_c.html#ade478ef1e770f166c79912ca729e5ba5", null ],
      [ "p_rx_descriptor_src_port", "group___r_m_a_c.html#a9fc48dba119f9c36b8e67f0fb6285351", null ],
      [ "write_queue_index", "group___r_m_a_c.html#ab37f91b591707937fa84778bcf0224f8", null ],
      [ "tx_running_queue_index", "group___r_m_a_c.html#a4b5b5bd2fc6764756a30a75c8b7039e8", null ],
      [ "p_last_sent_buffer", "group___r_m_a_c.html#ab06e788c829eb14da5e5b457fc61986a", null ],
      [ "tx_pending_buffer_queue", "group___r_m_a_c.html#a3232b23182d955b309b8f59d4334d454", null ],
      [ "tx_empty_buffer_queue", "group___r_m_a_c.html#ac774e7c09a3a12a341d8653469375ad4", null ],
      [ "write_descriptor_count", "group___r_m_a_c.html#aa892fd243595792c91ec81a2bed6dec7", null ],
      [ "p_next_reclaim_tx_descriptor", "group___r_m_a_c.html#a38de119320acf7121af1c28ef97624d7", null ],
      [ "p_last_tx_descriptor", "group___r_m_a_c.html#a608e08b7808cf5f1296ead757dfbb6a3", null ],
      [ "p_tx_descriptor_dst_port", "group___r_m_a_c.html#ac74b037f3bb20f81c48b8929629cbafc", null ],
      [ "buffer_node_pool", "group___r_m_a_c.html#a97a6ab039cfeee8de8de9049e3bf8fd7", null ],
      [ "p_rx_timestamp", "group___r_m_a_c.html#a7400d6e941195429665e54fd9b5fdf6d", null ],
      [ "tx_timestamp", "group___r_m_a_c.html#a9d6572796742a8bedd7589589e0235a5", null ],
      [ "tx_timestamp_seq_num", "group___r_m_a_c.html#aec2c5f6219dbf82a6c999439dbc62c8f", null ],
      [ "write_cfg", "group___r_m_a_c.html#a7a2c78769fbbdb945fd9d494a1d51a9c", null ],
      [ "previous_link_status", "group___r_m_a_c.html#a76fee7e8ba7944c175a580bb943a23f2", null ],
      [ "link_change", "group___r_m_a_c.html#a07a62a206792bbb57e1d9c09344bd2d4", null ],
      [ "link_establish_status", "group___r_m_a_c.html#a0fcb2107f9365a7f753a708e087a8b16", null ],
      [ "wake_on_lan", "group___r_m_a_c.html#a5c246a614971e9492662154ddc855af6", null ],
      [ "current_link_up_ports", "group___r_m_a_c.html#a323c1da2dee6165af087772d3dc9d622", null ],
      [ "last_link_up_ports", "group___r_m_a_c.html#a086d2a597f26d6f78c13f44a116fdafc", null ]
    ] ],
    [ "ether_previous_link_status_t", "group___r_m_a_c.html#ga84685e14baf908ba6180ecbfafc18621", [
      [ "ETHER_PREVIOUS_LINK_STATUS_DOWN", "group___r_m_a_c.html#gga84685e14baf908ba6180ecbfafc18621a0cb808fc5ef37f4af6a44e9f0156c123", null ],
      [ "ETHER_PREVIOUS_LINK_STATUS_UP", "group___r_m_a_c.html#gga84685e14baf908ba6180ecbfafc18621afc172a815ac21e377ad33af9f15ca4be", null ]
    ] ],
    [ "ether_link_change_t", "group___r_m_a_c.html#gab0df8da3261a6a2dc9b9b430c00c6ad2", [
      [ "ETHER_LINK_CHANGE_NO_CHANGE", "group___r_m_a_c.html#ggab0df8da3261a6a2dc9b9b430c00c6ad2aadfc4290b54066048b67e26e367907e3", null ],
      [ "ETHER_LINK_CHANGE_LINK_DOWN", "group___r_m_a_c.html#ggab0df8da3261a6a2dc9b9b430c00c6ad2a705aae645a6a1aa81ab26d15197c1456", null ],
      [ "ETHER_LINK_CHANGE_LINK_UP", "group___r_m_a_c.html#ggab0df8da3261a6a2dc9b9b430c00c6ad2a6c325e2fb4268597e346f6a21dfc4d02", null ]
    ] ],
    [ "ether_link_establish_status_t", "group___r_m_a_c.html#ga9a49b9f7718ca059e906c12de43c0784", [
      [ "ETHER_LINK_ESTABLISH_STATUS_DOWN", "group___r_m_a_c.html#gga9a49b9f7718ca059e906c12de43c0784aa8c8ee515baf9098d043094378fdf0c5", null ],
      [ "ETHER_LINK_ESTABLISH_STATUS_UP", "group___r_m_a_c.html#gga9a49b9f7718ca059e906c12de43c0784a52c3f79c649e8bb24e98b66480b2870f", null ]
    ] ],
    [ "rmac_transmission_discriptor_format_t", "group___r_m_a_c.html#ga906562b3f0e213d105963c7a2baeb4b1", [
      [ "RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_ETHERNET", "group___r_m_a_c.html#gga906562b3f0e213d105963c7a2baeb4b1a86f96f2bf803462824db954bbd41df93", null ],
      [ "RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT", "group___r_m_a_c.html#gga906562b3f0e213d105963c7a2baeb4b1a3abcb4be009b67bff63d1fd762503d4d", null ]
    ] ],
    [ "rmac_link_port_bitmask_t", "group___r_m_a_c.html#gaf63b8091fc3f2b4337d067ec6fe24d9a", [
      [ "RMAC_LINK_PORT_BITMASK_PORT0", "group___r_m_a_c.html#ggaf63b8091fc3f2b4337d067ec6fe24d9aa5727d8596de47326cdb4b1f328943a84", null ],
      [ "RMAC_LINK_PORT_BITMASK_PORT1", "group___r_m_a_c.html#ggaf63b8091fc3f2b4337d067ec6fe24d9aacf39d1c082e1d51afe29ce7147dd3f33", null ]
    ] ],
    [ "rmac_link_detection_t", "group___r_m_a_c.html#ga80e4c4190ea0838625b5787541fb8ade", [
      [ "RMAC_LINK_DETECTION_DEFAULT_PORTS_UP", "group___r_m_a_c.html#gga80e4c4190ea0838625b5787541fb8adeacb417d91508d9668cf70090ee421380d", null ],
      [ "RMAC_LINK_DETECTION_ALL_MONITORED_PORTS_UP", "group___r_m_a_c.html#gga80e4c4190ea0838625b5787541fb8adea3cd81fdcc29ad00b4570a09041de3ae4", null ],
      [ "RMAC_LINK_DETECTION_ANY_MONITORED_PORT_UP", "group___r_m_a_c.html#gga80e4c4190ea0838625b5787541fb8adeacab88fbe639a5d0ddf1f95879f69a646", null ]
    ] ],
    [ "R_RMAC_Open", "group___r_m_a_c.html#ga052caff07274427357117507a538e8c2", null ],
    [ "R_RMAC_Close", "group___r_m_a_c.html#gac014279a2fa944ef2326bb5a727ce9c0", null ],
    [ "R_RMAC_BufferRelease", "group___r_m_a_c.html#ga0fb1dfa67bcada0ce7fafed44a772519", null ],
    [ "R_RMAC_RxBufferUpdate", "group___r_m_a_c.html#gae264a546790ece09ebf725e0b7c06213", null ],
    [ "R_RMAC_LinkProcess", "group___r_m_a_c.html#ga876a68d8ec34d3736ff1c3e98927c888", null ],
    [ "R_RMAC_WakeOnLANEnable", "group___r_m_a_c.html#ga277354f6053e6d66639dac11efbb2bcd", null ],
    [ "R_RMAC_Read", "group___r_m_a_c.html#ga121ae669c4f311ecd10fd189dfa1de12", null ],
    [ "R_RMAC_Write", "group___r_m_a_c.html#gaab393ab423c240b4a4dba7472e1cf534", null ],
    [ "R_RMAC_TxStatusGet", "group___r_m_a_c.html#ga080a8964701568116bf95212b8a6d452", null ],
    [ "R_RMAC_CallbackSet", "group___r_m_a_c.html#ga3d04bd2fdf0676a7a2d992b5e8ff0b65", null ],
    [ "R_RMAC_SetWriteConfig", "group___r_m_a_c.html#gaabae2f3adcc92fae91041af247affc43", null ],
    [ "R_RMAC_GetTxTimestamp", "group___r_m_a_c.html#gade9b7430ef877c3ff44c9601339932e9", null ],
    [ "R_RMAC_GetRxTimestamp", "group___r_m_a_c.html#ga338bb68cc016993825595068ee274302", null ]
];