# Round 2 candidates: every firmware function (>= 10 tokens) in 0x0a00-0x16000

Best Dice per RTOS library, the decision under round 1's unchanged rule, and the overall top-1. `CAND` names are leads, not matches.

Historical snapshot note (Round 249): the `Size` column records the candidate-screen inputs from this 2026-12-02 analysis, not current authoritative function extents. In particular, row `0x13974`'s 238-byte size is superseded by the candidate raw span `[0x13974,0x139a4)` (48 bytes) in `research/source-captures/keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`. This later bound remains candidate-static and does not prove complete symbol ownership or runtime behavior.

| Address | Size | Tokens | Decision | Best FreeRTOS | Best Zephyr | Best ThreadX | Overall top-1 (margin, evidence) |
|---|---|---|---|---|---|---|---|
| `0xa2c` | 64 | 32 | - | - | - | - | `mcux-sdk:SDK_DelayAtLeastUs` (0.27, 0) |
| `0xa6c` | 50 | 21 | - | xTimerPendFunctionCall 0.38 | sys_clock_tick_get 0.40 | _tx_thread_stack_error_handler 0.37 | `littlefs:lfs_dir_fetch` (0.02, 3) |
| `0xa9c` | 56 | 25 | CAND | xQueuePeekFromISR 0.60 | z_pend_thread 0.55 | _txe_semaphore_ceiling_put 0.47 | `littlefs:lfs_file_read` (0.01, 0) |
| `0xae0` | 38 | 22 | - | - | - | - | - |
| `0xb06` | 668 | 291 | - | - | z_impl_k_pipe_read 0.27 | - | `zephyr:z_impl_k_pipe_read` (0.01, 9) |
| `0xda2` | 20 | 11 | - | xEventGroupGetStaticBuffer 0.45 | z_timeout_wait_inflight_spin 0.46 | SVC_Handler 0.40 | `zephyr:z_timeout_wait_inflight_spin` (0.01, 0) |
| `0xdb6` | 16 | 10 | - | xStreamBufferIsFull 0.48 | z_irq_spurious 0.47 | _txe_block_pool_prioritize 0.29 | `freertos-kernel:xStreamBufferIsFull` (0.01, 0) |
| `0xdc8` | 196 | 72 | - | xStreamBufferReceive 0.48 | z_heap_alloc_helper 0.40 | - | `freertos-kernel:xStreamBufferReceive` (0.00, 0) |
| `0xea8` | 262 | 91 | - | xTaskCreate 0.39 | k_heap_realloc 0.36 | - | `mcux-sdk:LPADC_GetGainConvResult` (0.03, 0) |
| `0xfd0` | 274 | 121 | - | xStreamBufferReceive 0.47 | k_heap_realloc 0.41 | _tx_thread_terminate 0.34 | `freertos-kernel:xStreamBufferReceive` (0.04, 0) |
| `0x1110` | 324 | 136 | - | xStreamBufferReceive 0.41 | k_heap_realloc 0.36 | - | `mcux-sdk:LPADC_GetGainConvResult` (0.01, 3) |
| `0x1290` | 252 | 101 | - | xStreamBufferReceive 0.43 | k_heap_realloc 0.38 | - | `mcux-sdk:LPADC_GetGainConvResult` (0.07, 3) |
| `0x13b8` | 262 | 157 | - | prvAddCurrentTaskToDelayedList 0.36 | z_impl_k_pipe_close 0.34 | _txe_timer_create 0.34 | `littlefs:lfs_dir_find` (0.00, 4) |
| `0x14f0` | 668 | 417 | - | - | register_events 0.26 | - | `littlefs:lfs_dir_commitcrc` (0.00, 29) |
| `0x17b8` | 118 | 64 | - | xStreamBufferSendFromISR 0.35 | cancel_sync_locked 0.35 | _tx_semaphore_create 0.33 | `littlefs:lfs_dir_commitprog` (0.04, 1) |
| `0x1858` | 144 | 64 | - | prvWriteBytesToBuffer 0.41 | z_impl_k_condvar_wait 0.43 | _tx_thread_shell_entry 0.31 | `zephyr:z_impl_k_condvar_wait` (0.00, 3) |
| `0x1a50` | 214 | 110 | - | xStreamBufferReceive 0.39 | k_heap_realloc 0.36 | _tx_thread_wait_abort 0.34 | `freertos-kernel:xStreamBufferReceive` (0.00, 6) |
| `0x1b40` | 444 | 222 | - | xTaskResumeAll 0.36 | arm_m_do_switch 0.39 | _tx_thread_create 0.34 | `zephyr:arm_m_do_switch` (0.02, 73) |
| `0x1d04` | 84 | 63 | - | prvSampleTimeNow 0.47 | z_impl_k_thread_create 0.39 | _tx_thread_initialize 0.39 | `freertos-kernel:prvSampleTimeNow` (0.04, 0) |
| `0x1d70` | 196 | 143 | - | prvAddNewTaskToReadyList 0.36 | z_sched_wake_thread_locked 0.31 | _tx_semaphore_prioritize 0.31 | `mcux-sdk:CLOCK_GetFreq` (0.04, 4) |
| `0x1ed0` | 198 | 149 | - | prvAddNewTaskToReadyList 0.36 | sys_clock_announce_locked 0.35 | _txe_thread_create 0.35 | `mcux-sdk:CLOCK_GetFreq` (0.01, 4) |
| `0x1fa4` | 190 | 109 | - | xTaskCreate 0.38 | k_mem_slab_alloc 0.34 | _tx_semaphore_ceiling_put 0.34 | `mcux-sdk:I2C_RTOS_Init` (0.00, 3) |
| `0x2368` | 216 | 123 | - | ulTaskGenericNotifyTake 0.37 | z_impl_k_msgq_get 0.36 | _tx_thread_terminate 0.35 | `mcux-sdk:USART_RTOS_Receive` (0.00, 9) |
| `0x245c` | 148 | 82 | - | xTaskCreate 0.47 | k_work_cancel_delayable_sync 0.39 | _tx_thread_terminate 0.35 | `freertos-kernel:xTaskCreate` (0.04, 3) |
| `0x2504` | 1472 | 761 | - | - | register_events 0.32 | _tx_queue_receive 0.27 | `zephyr:register_events` (0.03, 17) |
| `0x2ee4` | 232 | 141 | - | xTaskAbortDelay 0.31 | z_impl_k_msgq_get 0.30 | _tx_mutex_delete 0.29 | `freertos-kernel:xTaskAbortDelay` (0.00, 4) |
| `0x2fdc` | 106 | 55 | - | ulTaskGenericNotifyTake 0.45 | z_impl_k_timer_stop 0.39 | _tx_semaphore_put 0.39 | `freertos-kernel:ulTaskGenericNotifyTake` (0.03, 0) |
| `0x3064` | 186 | 108 | - | vTaskDelete 0.42 | z_try_abort_timeout 0.38 | _tx_timer_initialize 0.36 | `freertos-kernel:vTaskDelete` (0.02, 3) |
| `0x31e0` | 128 | 69 | - | xTaskCreateStatic 0.49 | z_impl_k_thread_create 0.44 | _tx_thread_initialize 0.40 | `freertos-kernel:xTaskCreateStatic` (0.04, 0) |
| `0x32a8` | 112 | 64 | - | xQueueReceiveFromISR 0.41 | arm_m_new_stack 0.42 | _tx_thread_initialize 0.40 | `zephyr:arm_m_new_stack` (0.01, 0) |
| `0x3324` | 294 | 205 | - | xTaskIncrementTick 0.39 | halt_thread 0.34 | _tx_event_flags_set 0.32 | `freertos-kernel:xTaskIncrementTick` (0.00, 2) |
| `0x3458` | 28 | 17 | - | xEventGroupClearBits 0.50 | - | _tx_initialize_kernel_setup 0.45 | `mcux-sdk:FLEXCOMM_SetIRQHandler` (0.01, 0) |
| `0x347c` | 78 | 52 | - | xStreamBufferIsFull 0.33 | k_thread_state_str 0.34 | _tx_thread_secure_stack_context_save 0.27 | `mcux-sdk:FLEXCOMM_SetIRQHandler` (0.03, 0) |
| `0x34d8` | 46 | 31 | - | xTimerPendFunctionCall 0.42 | z_impl_k_queue_init 0.40 | _tx_mutex_thread_release 0.36 | `mcux-sdk:USART_GetInstance` (0.04, 0) |
| `0x35e4` | 136 | 57 | CAND | xStreamBufferReceiveFromISR 0.55 | z_heap_alloc_helper 0.47 | _txe_timer_create 0.31 | `freertos-kernel:xStreamBufferReceiveFromISR` (0.07, 0) |
| `0x36d4` | 86 | 47 | - | xTaskPeriodicDelay 0.35 | k_thread_state_str 0.32 | - | `freertos-kernel:xTaskPeriodicDelay` (0.00, 0) |
| `0x3738` | 54 | 33 | - | xTaskPeriodicDelay 0.36 | z_impl_k_thread_create 0.33 | - | `freertos-kernel:xTaskPeriodicDelay` (0.01, 0) |
| `0x377c` | 22 | 14 | CAND | xEventGroupClearBitsFromISR 0.61 | reschedule_locked 0.60 | _txe_event_flags_info_get 0.43 | `mcux-sdk:FLEXCOMM_GetInstance` (0.00, 0) |
| `0x3798` | 152 | 84 | - | xTaskGenericNotifyWait 0.37 | k_thread_state_str 0.39 | _tx_timer_info_get 0.31 | `littlefs:lfs_bd_prog` (0.00, 0) |
| `0x3884` | 26 | 21 | - | PendSV_Handler 0.48 | z_impl_k_thread_name_set 0.50 | _txe_block_pool_prioritize 0.43 | `mcux-sdk:SPI_SlaveGetDefaultConfig` (0.00, 0) |
| `0x38ac` | 56 | 33 | - | xTaskCatchUpTicks 0.47 | arm_m_must_switch 0.52 | _txe_thread_time_slice_change 0.41 | `zephyr:arm_m_must_switch` (0.01, 0) |
| `0x3900` | 112 | 58 | - | ulTaskGenericNotifyTake 0.42 | z_impl_device_get_binding 0.37 | _tx_thread_shell_entry 0.36 | `freertos-kernel:ulTaskGenericNotifyTake` (0.02, 0) |
| `0x39b8` (settings_registry_id2_read_verify) | 160 | 82 | - | xQueueReceiveFromISR 0.44 | z_impl_k_queue_get 0.42 | _tx_thread_initialize 0.38 | `littlefs:lfs_bd_crc` (0.05, 0) |
| `0x3bcc` (settings_registry_id2_clear_on_erase_fail) | 60 | 32 | - | vTaskEndScheduler 0.52 | z_work_submit_to_queue 0.51 | _tx_misra_thread_stack_check 0.44 | `freertos-kernel:vTaskEndScheduler` (0.01, 0) |
| `0x3c0c` | 18 | 11 | CAND | uxTaskPriorityGet 0.75 | elapsed 0.76 | _tx_thread_stack_error_handler 0.64 | `mcux-sdk:SCT0_DriverIRQHandler` (0.04, 0) |
| `0x3c40` | 18 | 13 | CAND | xStreamBufferIsEmpty 0.64 | z_timeout_inflight_superseded 0.55 | _tx_thread_identify 0.48 | `freertos-kernel:xStreamBufferIsEmpty` (0.02, 0) |
| `0x3c6c` | 12 | 10 | CAND | xPortIsInsideInterrupt 0.71 | k_is_in_isr 0.71 | _tx_thread_stack_error_notify 0.50 | `mcux-sdk:SCTIMER_GetInstance` (0.00, 0) |
| `0x3c88` (dispatch_command11_cal) | 402 | 266 | - | prvTimerTask 0.36 | halt_thread 0.33 | _tx_mutex_put 0.30 | `freertos-kernel:prvTimerTask` (0.01, 0) |
| `0x3e74` | 132 | 72 | - | xTaskGenericNotifyWait 0.30 | k_thread_state_str 0.34 | - | `littlefs:lfs_bd_crc` (0.01, 0) |
| `0x3f0c` | 288 | 166 | - | prvAddCurrentTaskToDelayedList 0.34 | z_add_timeout 0.30 | _tx_block_pool_create 0.32 | `freertos-kernel:prvAddCurrentTaskToDelayedList` (0.00, 5) |
| `0x404c` | 112 | 54 | - | xTaskCreate 0.45 | k_queue_unique_append 0.44 | _tx_thread_shell_entry 0.34 | `freertos-kernel:xTaskCreate` (0.01, 0) |
| `0x4114` | 26 | 14 | CAND | vTaskPlaceOnEventList 0.64 | elapsed 0.58 | _txe_timer_change 0.47 | `freertos-kernel:vTaskPlaceOnEventList` (0.05, 0) |
| `0x413c` | 164 | 85 | - | xTaskCreateStatic 0.39 | z_impl_k_thread_create 0.38 | _tx_timer_initialize 0.40 | `mcux-sdk:CLOCK_EnableUsbfs0DeviceClock` (0.02, 64) |
| `0x4200` | 64 | 34 | CAND | xQueuePeekFromISR 0.53 | arch_switch_to_main_thread 0.48 | _tx_initialize_kernel_setup 0.46 | `mcux-sdk:USART_RTOS_Deinit` (0.08, 2) |
| `0x4268` | 54 | 29 | CAND | xQueueCreateMutexStatic 0.59 | z_work_submit_to_queue 0.58 | _txe_thread_info_get 0.48 | `freertos-kernel:xQueueCreateMutexStatic` (0.01, 0) |
| `0x42b0` | 106 | 60 | - | xQueuePeekFromISR 0.47 | k_work_cancel_delayable_sync 0.48 | _tx_timer_create 0.37 | `littlefs:lfs_dir_commitprog` (0.02, 0) |
| `0x4324` | 24 | 15 | CAND | xEventGroupClearBitsFromISR 0.64 | k_work_poll_submit 0.57 | _txe_thread_terminate 0.33 | `freertos-kernel:xEventGroupClearBitsFromISR` (0.06, 0) |
| `0x4344` | 40 | 20 | - | xPortStartScheduler 0.51 | arm_m_must_switch 0.53 | _tx_timer_activate 0.39 | `zephyr:arm_m_must_switch` (0.02, 0) |
| `0x4370` (dispatch_command9) | 1736 | 921 | - | - | register_events 0.29 | - | `littlefs:lfs_rename` (0.00, 32) |
| `0x4a6c` (usb_normal_mode_receive_validate) | 88 | 60 | - | xQueueGenericReset 0.37 | z_sched_lock_reschedule 0.38 | _txe_semaphore_get 0.37 | `zephyr:z_sched_lock_reschedule` (0.01, 1) |
| `0x4b10` | 42 | 24 | CAND | xTimerPendFunctionCallFromISR 0.58 | z_pend_thread 0.65 | _txe_event_flags_info_get 0.38 | `zephyr:z_pend_thread` (0.03, 0) |
| `0x4b44` | 78 | 44 | - | xTaskGenericNotifyStateClear 0.46 | z_pend_thread 0.41 | - | `freertos-kernel:xTaskGenericNotifyStateClear` (0.01, 0) |
| `0x4b9c` | 50 | 26 | CAND | vTaskPlaceOnEventList 0.60 | z_pend_thread 0.53 | - | `freertos-kernel:vTaskPlaceOnEventList` (0.03, 0) |
| `0x4bd8` | 56 | 33 | - | xQueueTakeMutexRecursive 0.48 | z_impl_k_msgq_alloc_init 0.50 | _txe_thread_secure_stack_allocate 0.41 | `zephyr:z_impl_k_msgq_alloc_init` (0.02, 3) |
| `0x4d9c` | 446 | 246 | - | prvTimerTask 0.33 | z_impl_k_pipe_write 0.32 | _txe_thread_create 0.30 | `littlefs:lfs_dir_find` (0.03, 4) |
| `0x4f8c` | 64 | 31 | - | xTimerPendFunctionCallFromISR 0.46 | z_pend_thread 0.48 | - | `zephyr:z_pend_thread` (0.01, 0) |
| `0x500c` | 74 | 39 | - | xQueuePeekFromISR 0.47 | k_queue_unique_append 0.47 | _txe_thread_secure_stack_allocate 0.38 | `zephyr:k_queue_unique_append` (0.00, 0) |
| `0x505c` | 40 | 26 | - | xTimerPendFunctionCall 0.51 | z_impl_k_event_wait_all 0.45 | _tx_timer_expiration_process 0.43 | `freertos-kernel:xTimerPendFunctionCall` (0.01, 0) |
| `0x508c` | 152 | 77 | - | ulTaskGenericNotifyTake 0.42 | k_queue_remove 0.36 | _tx_thread_wait_abort 0.33 | `freertos-kernel:ulTaskGenericNotifyTake` (0.01, 0) |
| `0x51d4` | 100 | 65 | - | vTaskStartScheduler 0.37 | wait_for 0.33 | _tx_thread_secure_mode_stack_free 0.28 | `freertos-kernel:vTaskStartScheduler` (0.01, 1) |
| `0x5254` | 240 | 124 | - | xQueueReceive 0.39 | k_heap_realloc 0.33 | _tx_thread_terminate 0.31 | `freertos-kernel:xQueueReceive` (0.01, 0) |
| `0x55b4` | 28 | 21 | - | xStreamBufferSetTriggerLevel 0.49 | k_heap_alloc 0.46 | _txe_thread_time_slice_change 0.38 | `freertos-kernel:xStreamBufferSetTriggerLevel` (0.02, 0) |
| `0x5674` | 68 | 31 | - | vTaskPlaceOnEventList 0.49 | k_queue_append 0.48 | - | `freertos-kernel:vTaskPlaceOnEventList` (0.01, 0) |
| `0x56bc` | 28 | 21 | - | vListInsertEnd 0.52 | z_impl_k_msgq_get_attrs 0.47 | __tx_ts_restore 0.35 | `mcux-sdk:SCTIMER_Deinit` (0.01, 0) |
| `0x56ec` | 68 | 31 | - | prvProcessExpiredTimer 0.47 | arm_m_must_switch 0.46 | _txe_thread_secure_stack_allocate 0.39 | `freertos-kernel:prvProcessExpiredTimer` (0.00, 0) |
| `0x5744` | 36 | 26 | - | xStreamBufferSpacesAvailable 0.51 | z_thread_malloc 0.43 | _tx_mutex_thread_release 0.42 | `littlefs:lfs_fs_parent_match` (0.01, 1) |
| `0x5ef4` | 54 | 26 | - | xQueueCreateMutexStatic 0.49 | z_work_submit_to_queue 0.51 | _txe_semaphore_ceiling_put 0.38 | `littlefs:lfs_fs_size_` (0.00, 0) |
| `0x5f70` | 292 | 159 | - | prvAddCurrentTaskToDelayedList 0.35 | work_flush_locked 0.35 | _tx_thread_system_suspend 0.34 | `mcux-sdk:SCTIMER_SetupPwm` (0.03, 22) |
| `0x6098` | 68 | 39 | - | - | - | - | - |
| `0x63cc` | 44 | 33 | - | prvResetNextTaskUnblockTime 0.48 | arm_m_legacy_exit 0.41 | _tx_mutex_thread_release 0.44 | `freertos-kernel:prvResetNextTaskUnblockTime` (0.00, 0) |
| `0x64e4` | 20 | 13 | CAND | xEventGroupSetBitsFromISR 0.76 | reschedule_locked 0.63 | _tx_misra_memset 0.57 | `freertos-kernel:xEventGroupSetBitsFromISR` (0.03, 0) |
| `0x650c` | 36 | 28 | - | xStreamBufferSetTriggerLevel 0.41 | arm_m_must_switch 0.45 | _tx_semaphore_info_get 0.37 | `zephyr:arm_m_must_switch` (0.03, 0) |
| `0x6560` | 42 | 18 | CAND | xEventGroupGetBitsFromISR 0.67 | z_thread_malloc 0.54 | _txe_event_flags_set_notify 0.50 | `freertos-kernel:xEventGroupGetBitsFromISR` (0.07, 0) |
| `0x65c0` | 20 | 13 | CAND | xEventGroupSetBitsFromISR 0.76 | reschedule_locked 0.63 | _tx_misra_memset 0.57 | `freertos-kernel:xEventGroupSetBitsFromISR` (0.03, 0) |
| `0x6604` | 98 | 60 | - | prvReadMessageFromBuffer 0.44 | z_impl_k_poll_signal_raise 0.41 | _txe_thread_reset 0.35 | `freertos-kernel:prvReadMessageFromBuffer` (0.01, 2) |
| `0x6670` | 114 | 62 | - | xStreamBufferReceiveFromISR 0.47 | z_impl_k_condvar_wait 0.45 | _tx_thread_initialize 0.39 | `mcux-sdk:I2C_RTOS_Init` (0.01, 0) |
| `0x66f8` | 488 | 305 | - | prvTimerTask 0.30 | register_events 0.31 | - | `littlefs:lfs_dir_find` (0.03, 2) |
| `0x6930` | 46 | 32 | - | xTaskGenericNotifyStateClear 0.39 | k_queue_unique_append 0.38 | _txe_thread_time_slice_change 0.33 | `freertos-kernel:xTaskGenericNotifyStateClear` (0.00, 0) |
| `0x698c` | 18 | 11 | CAND | xEventGroupSetBitsFromISR 0.74 | reschedule_locked 0.71 | _tx_thread_stack_error_handler 0.55 | `mcux-sdk:SPI_SetDummyData` (0.04, 0) |
| `0x69b4` | 38 | 21 | CAND | vTaskPlaceOnEventList 0.63 | z_timeout_expires 0.56 | _tx_thread_stack_error_handler 0.50 | `freertos-kernel:vTaskPlaceOnEventList` (0.05, 0) |
| `0x6a00` | 18 | 11 | CAND | xEventGroupSetBitsFromISR 0.74 | reschedule_locked 0.71 | _tx_thread_stack_error_handler 0.55 | `mcux-sdk:SPI_SetDummyData` (0.04, 0) |
| `0x6a1c` | 140 | 83 | - | vTaskResume 0.41 | move_current_to_end_of_prio_q 0.37 | _tx_timer_initialize 0.34 | `freertos-kernel:vTaskResume` (0.01, 0) |
| `0x6ae4` | 24 | 15 | CAND | xPortStartScheduler 0.60 | k_queue_merge_slist 0.56 | _tx_thread_stack_error_notify 0.56 | `mcux-sdk:CLOCK_SetupI2SMClkClocking` (0.04, 0) |
| `0x6b48` | 106 | 68 | - | prvWriteMessageToBuffer 0.42 | k_mbox_get 0.40 | _tx_semaphore_ceiling_put 0.37 | `littlefs:lfs_fs_mkconsistent` (0.01, 10) |
| `0x6bbc` | 66 | 42 | - | uxTaskPriorityGetFromISR 0.46 | z_impl_k_thread_create 0.42 | _tx_byte_pool_info_get 0.40 | `mcux-sdk:USART_RTOS_Deinit` (0.04, 0) |
| `0x6c18` | 30 | 19 | CAND | uxTaskPriorityGet 0.56 | statics_init 0.54 | _txe_block_pool_info_get 0.46 | `freertos-kernel:uxTaskPriorityGet` (0.00, 0) |
| `0x6c3c` | 130 | 69 | - | xTaskCreateStatic 0.42 | k_thread_state_str 0.40 | _tx_thread_shell_entry 0.35 | `freertos-kernel:xTaskCreateStatic` (0.01, 0) |
| `0x6ce8` | 72 | 34 | - | uxTaskPriorityGetFromISR 0.46 | z_handle_obj_poll_events 0.42 | _tx_mutex_thread_release 0.44 | `freertos-kernel:uxTaskPriorityGetFromISR` (0.00, 0) |
| `0x6d38` | 20 | 11 | CAND | xTaskGetTickCountFromISR 0.78 | z_thread_malloc 0.63 | _tx_thread_stack_error_handler 0.55 | `mcux-sdk:SPI_SetDummyData` (0.00, 0) |
| `0x6d88` | 442 | 210 | - | xQueueSemaphoreTake 0.38 | z_add_timeout 0.29 | _tx_thread_terminate 0.31 | `freertos-kernel:xQueueSemaphoreTake` (0.03, 3) |
| `0x7068` | 20 | 14 | CAND | vTaskMissedYield 0.57 | z_impl_k_poll_signal_check 0.52 | _tx_time_set 0.45 | `freertos-kernel:vTaskMissedYield` (0.01, 0) |
| `0x7084` | 30 | 24 | - | xTimerGenericCommandFromISR 0.39 | z_timeout_inflight_superseded 0.38 | _txe_thread_secure_stack_allocate 0.38 | `freertos-kernel:xTimerGenericCommandFromISR` (0.01, 0) |
| `0x70b4` | 28 | 21 | - | eTaskGetState 0.45 | z_timeout_q_first 0.53 | _tx_thread_time_slice_change 0.41 | `zephyr:z_timeout_q_first` (0.08, 0) |
| `0x73b4` | 24 | 15 | CAND | xPortStartScheduler 0.53 | k_queue_merge_slist 0.69 | _txe_block_pool_info_get 0.48 | `zephyr:k_queue_merge_slist` (0.14, 3) |
| `0x73d0` (storage_backend_register_vtable) | 24 | 15 | CAND | xPortStartScheduler 0.53 | k_queue_merge_slist 0.69 | _txe_block_pool_info_get 0.48 | `zephyr:k_queue_merge_slist` (0.14, 3) |
| `0x73ec` | 26 | 10 | CAND | xEventGroupSetBitsFromISR 0.56 | reschedule_locked 0.57 | _txe_block_pool_info_get 0.33 | `zephyr:reschedule_locked` (0.02, 0) |
| `0x7404` | 140 | 67 | - | vTaskDelete 0.42 | z_impl_k_condvar_broadcast 0.37 | _tx_thread_shell_entry 0.38 | `freertos-kernel:vTaskDelete` (0.02, 0) |
| `0x7430` | 126 | 63 | - | ulTaskGenericNotifyTake 0.43 | k_queue_unique_append 0.38 | _tx_initialize_kernel_enter 0.36 | `freertos-kernel:ulTaskGenericNotifyTake` (0.02, 0) |
| `0x752c` | 18 | 13 | CAND | eTaskGetState 0.70 | z_timeout_q_first 0.82 | _tx_thread_stack_error_notify 0.52 | `zephyr:z_timeout_q_first` (0.12, 0) |
| `0x7548` | 30 | 17 | CAND | vPortExitCritical 0.55 | arm_m_must_switch 0.57 | _tx_timer_activate 0.42 | `zephyr:arm_m_must_switch` (0.01, 0) |
| `0x772c` | 108 | 54 | - | xTaskCreateStatic 0.48 | z_impl_k_queue_cancel_wait 0.42 | _tx_semaphore_ceiling_put 0.35 | `freertos-kernel:xTaskCreateStatic` (0.03, 0) |
| `0x779c` | 98 | 48 | - | xTaskCreateStatic 0.53 | z_impl_k_condvar_wait 0.50 | _tx_thread_info_get 0.41 | `freertos-kernel:xTaskCreateStatic` (0.01, 0) |
| `0x7804` | 202 | 135 | - | xStreamBufferReceive 0.38 | k_heap_realloc 0.35 | _tx_thread_terminate 0.34 | `mcux-sdk:USART_RTOS_Receive` (0.02, 3) |
| `0x78d4` | 40 | 30 | - | xEventGroupCreate 0.51 | k_heap_calloc 0.46 | - | `mcux-sdk:LPADC_GetDefaultConfig` (0.01, 0) |
| `0x7994` | 164 | 86 | - | xTaskCreateStatic 0.39 | k_queue_unique_append 0.39 | _tx_thread_terminate 0.32 | `freertos-kernel:xTaskCreateStatic` (0.00, 0) |
| `0x7e7c` | 48 | 30 | - | xPortStartScheduler 0.53 | z_impl_k_thread_name_set 0.49 | _tx_initialize_kernel_enter 0.47 | `freertos-kernel:xPortStartScheduler` (0.03, 0) |
| `0x7ed4` | 170 | 85 | - | xQueueGenericSendFromISR 0.43 | k_heap_realloc 0.39 | _txe_byte_pool_create 0.37 | `freertos-kernel:xQueueGenericSendFromISR` (0.00, 0) |
| `0x7fa8` | 48 | 28 | - | xTimerGenericCommandFromISR 0.51 | statics_init 0.49 | _txe_thread_delete 0.47 | `freertos-kernel:xTimerGenericCommandFromISR` (0.01, 0) |
| `0x7fe0` | 78 | 51 | - | prvSampleTimeNow 0.48 | z_timeout_expires 0.47 | _txe_block_allocate 0.45 | `freertos-kernel:prvSampleTimeNow` (0.01, 0) |
| `0x8038` | 52 | 33 | - | vTaskSetTimeOutState 0.44 | z_impl_device_get_binding 0.44 | _tx_misra_thread_stack_check 0.46 | `threadx:_tx_misra_thread_stack_check` (0.01, 0) |
| `0x8074` | 40 | 27 | - | xTimerPendFunctionCall 0.50 | init_mem_slab_module 0.51 | _tx_misra_thread_stack_check 0.48 | `zephyr:init_mem_slab_module` (0.01, 0) |
| `0x80ec` | 54 | 35 | - | xStreamBufferSpacesAvailable 0.43 | k_queue_merge_slist 0.39 | _txe_event_flags_set 0.47 | `threadx:_txe_event_flags_set` (0.02, 0) |
| `0x812c` | 54 | 35 | - | xStreamBufferSpacesAvailable 0.46 | k_queue_merge_slist 0.43 | _txe_event_flags_set 0.51 | `threadx:_txe_event_flags_set` (0.02, 0) |
| `0x816c` | 52 | 23 | CAND | uxQueueMessagesWaiting 0.46 | k_queue_prepend 0.56 | _tx_thread_stack_error_handler 0.30 | `littlefs:lfs_dir_fetch` (0.00, 0) |
| `0x81a4` | 14 | 11 | CAND | xStreamBufferIsEmpty 0.73 | z_timeout_q_first 0.70 | _txe_block_pool_prioritize 0.55 | `freertos-kernel:xStreamBufferIsEmpty` (0.03, 0) |
| `0x827c` | 54 | 40 | - | xStreamBufferIsFull 0.44 | wait_for 0.35 | _tx_mutex_thread_release 0.46 | `threadx:_tx_mutex_thread_release` (0.02, 0) |
| `0x82c8` | 70 | 49 | - | xTaskDelayUntil 0.39 | wait_for 0.40 | _tx_mutex_thread_release 0.41 | `threadx:_tx_mutex_thread_release` (0.01, 0) |
| `0x833c` | 110 | 78 | - | xTaskDelayUntil 0.32 | z_impl_k_queue_get 0.30 | _tx_thread_secure_mode_stack_initialize 0.29 | `mcux-sdk:SCTIMER_GetDefaultConfig` (0.04, 0) |
| `0x83b8` | 34 | 26 | - | xStreamBufferSpacesAvailable 0.51 | z_timeout_wait_inflight_spin 0.51 | _tx_mutex_thread_release 0.40 | `zephyr:z_timeout_wait_inflight_spin` (0.00, 0) |
| `0x83ec` | 32 | 26 | - | xStreamBufferIsFull 0.44 | z_timeout_wait_inflight_spin 0.47 | _tx_mutex_thread_release 0.40 | `zephyr:z_timeout_wait_inflight_spin` (0.01, 0) |
| `0x859c` | 12 | 11 | CAND | vTaskMissedYield 0.67 | z_impl_k_event_init 0.70 | _tx_time_set 0.53 | `zephyr:z_impl_k_event_init` (0.03, 0) |
| `0x8620` | 184 | 98 | - | xQueueGenericCreateStatic 0.37 | z_impl_k_sem_give 0.35 | _tx_mutex_create 0.34 | `freertos-kernel:xQueueGenericCreateStatic` (0.00, 1) |
| `0x8b40` | 350 | 183 | - | vTaskDelete 0.35 | sys_clock_announce_locked 0.33 | _tx_event_flags_set 0.33 | `mcux-sdk:I2C_MasterTransferBlocking` (0.01, 5) |
| `0x8e28` | 14 | 11 | CAND | xStreamBufferIsEmpty 0.73 | z_timeout_q_first 0.70 | _txe_block_pool_prioritize 0.55 | `freertos-kernel:xStreamBufferIsEmpty` (0.03, 0) |
| `0x8f3c` | 268 | 151 | - | xQueueReceive 0.40 | k_heap_realloc 0.38 | _txe_timer_create 0.34 | `mcux-sdk:I2C_MasterTransferBlocking` (0.00, 2) |
| `0x9064` | 26 | 18 | CAND | prvTaskExitError 0.48 | z_arm_interrupt_init 0.50 | _txe_block_pool_prioritize 0.41 | `mcux-sdk:FLEXCOMM_GetInstance` (0.00, 0) |
| `0x90a0` | 50 | 26 | - | xQueuePeekFromISR 0.47 | arm_m_must_switch 0.51 | _txe_event_flags_set_notify 0.45 | `zephyr:arm_m_must_switch` (0.02, 0) |
| `0x90d8` | 18 | 12 | - | - | - | - | - |
| `0x90f0` | 64 | 36 | - | xStreamBufferNextMessageLengthBytes 0.40 | z_work_submit_to_queue 0.42 | _txe_block_pool_info_get 0.33 | `zephyr:z_work_submit_to_queue` (0.01, 0) |
| `0x9134` | 128 | 66 | - | xQueueGenericCreate 0.32 | z_impl_k_thread_create 0.34 | _txe_event_flags_get 0.33 | `littlefs:lfs_commitattr` (0.02, 0) |
| `0x91fc` | 74 | 48 | - | prvReadMessageFromBuffer 0.37 | z_impl_k_stack_alloc_init 0.31 | _txe_thread_priority_change 0.32 | `freertos-kernel:prvReadMessageFromBuffer` (0.01, 2) |
| `0x9308` | 70 | 47 | - | uxTaskGetStackHighWaterMark 0.39 | z_impl_device_get_binding 0.35 | _txe_thread_time_slice_change 0.35 | `freertos-kernel:uxTaskGetStackHighWaterMark` (0.00, 0) |
| `0x935c` (keymap_flush_dirty_bindings) | 242 | 135 | - | prvAddCurrentTaskToDelayedList 0.39 | k_heap_realloc 0.36 | _tx_timer_info_get 0.34 | `littlefs:lfs_dir_commit_commit` (0.01, 2) |
| `0x9564` | 116 | 56 | - | xTaskCreateStatic 0.43 | k_queue_unique_append 0.41 | _txe_semaphore_create 0.36 | `freertos-kernel:xTaskCreateStatic` (0.01, 0) |
| `0x9610` | 14 | 11 | CAND | xStreamBufferIsEmpty 0.73 | z_timeout_q_first 0.70 | _txe_block_pool_prioritize 0.55 | `freertos-kernel:xStreamBufferIsEmpty` (0.03, 0) |
| `0x9624` | 52 | 23 | CAND | uxQueueMessagesWaiting 0.46 | k_queue_prepend 0.56 | _tx_thread_stack_error_handler 0.30 | `littlefs:lfs_dir_fetch` (0.00, 0) |
| `0x965c` | 14 | 11 | CAND | xStreamBufferIsEmpty 0.73 | z_timeout_q_first 0.70 | _txe_block_pool_prioritize 0.55 | `freertos-kernel:xStreamBufferIsEmpty` (0.03, 0) |
| `0x9694` | 34 | 24 | - | xStreamBufferIsEmpty 0.46 | z_timeout_inflight_superseded 0.43 | - | `mcux-sdk:SCTIMER_IncreaseState` (0.05, 0) |
| `0x97ac` | 126 | 61 | - | xQueueReceiveFromISR 0.44 | k_work_cancel_delayable_sync 0.45 | _txe_semaphore_create 0.35 | `mcux-sdk:SPI_RTOS_Init` (0.02, 0) |
| `0x9838` | 144 | 81 | - | ulTaskGenericNotifyTake 0.44 | k_work_queue_run 0.39 | _tx_thread_terminate 0.37 | `freertos-kernel:ulTaskGenericNotifyTake` (0.00, 0) |
| `0x98dc` | 156 | 77 | - | ulTaskGenericNotifyTake 0.42 | k_heap_realloc 0.40 | _tx_thread_wait_abort 0.33 | `freertos-kernel:ulTaskGenericNotifyTake` (0.00, 0) |
| `0x998c` | 86 | 52 | - | vTaskSuspend 0.44 | z_sched_lock_reschedule 0.43 | _tx_initialize_kernel_enter 0.42 | `freertos-kernel:vTaskSuspend` (0.00, 0) |
| `0x9a80` | 40 | 17 | CAND | xEventGroupClearBitsFromISR 0.54 | k_heap_alloc 0.52 | _txe_thread_info_get 0.39 | `littlefs:lfs_dir_fetch` (0.06, 0) |
| `0x9aac` | 118 | 59 | - | xStreamBufferSendCompletedFromISR 0.46 | z_thread_alloc_helper 0.44 | _txe_thread_reset 0.41 | `freertos-kernel:xStreamBufferSendCompletedFromISR` (0.00, 0) |
| `0x9b30` | 116 | 76 | - | xStreamBufferReceiveFromISR 0.38 | signal_poll_event 0.36 | _tx_thread_wait_abort 0.33 | `mcux-sdk:I2C_RTOS_Init` (0.01, 0) |
| `0x9be0` | 14 | 11 | CAND | xStreamBufferIsEmpty 0.73 | z_timeout_q_first 0.70 | _txe_block_pool_prioritize 0.55 | `freertos-kernel:xStreamBufferIsEmpty` (0.03, 0) |
| `0x9ef0` | 52 | 18 | CAND | xQueuePeekFromISR 0.60 | z_pend_thread 0.59 | _tx_misra_memset 0.54 | `littlefs:lfs_file_read` (0.01, 0) |
| `0x9f30` | 108 | 61 | - | xTaskGenericNotifyStateClear 0.36 | z_impl_device_get_binding 0.38 | _tx_block_pool_cleanup 0.36 | `zephyr:z_impl_device_get_binding` (0.00, 0) |
| `0x9fc8` | 142 | 90 | - | vTaskDelete 0.39 | wait_for 0.37 | _tx_thread_wait_abort 0.35 | `mcux-sdk:SPI_RTOS_Init` (0.02, 0) |
| `0xa05c` | 234 | 135 | - | xTaskGenericNotifyWait 0.39 | z_impl_k_msgq_get 0.33 | _txe_block_pool_create 0.33 | `freertos-kernel:xTaskGenericNotifyWait` (0.03, 0) |
| `0xa1f4` (settings_registry_lookup_by_id) | 72 | 45 | - | xTaskDelayUntil 0.46 | z_impl_device_get_binding 0.48 | _txe_semaphore_ceiling_put 0.42 | `zephyr:z_impl_device_get_binding` (0.02, 0) |
| `0xa284` | 84 | 47 | - | prvProcessExpiredTimer 0.42 | k_queue_unique_append 0.39 | _txe_thread_secure_stack_allocate 0.37 | `littlefs:lfs_fs_mkconsistent` (0.01, 0) |
| `0xa2e4` | 50 | 27 | - | prvReloadTimer 0.52 | arm_m_must_switch 0.42 | _txe_thread_secure_stack_allocate 0.36 | `freertos-kernel:prvReloadTimer` (0.06, 0) |
| `0xa320` | 40 | 19 | CAND | xTaskCatchUpTicks 0.61 | z_thread_malloc 0.52 | _tx_thread_stack_error_handler 0.40 | `freertos-kernel:xTaskCatchUpTicks` (0.04, 0) |
| `0xa35c` | 46 | 33 | - | uxTaskGetStackHighWaterMark 0.42 | statics_init 0.48 | _txe_thread_delete 0.39 | `littlefs:lfs_pair_cmp` (0.02, 0) |
| `0xa394` | 38 | 24 | - | vPortExitCritical 0.45 | z_fatal_error 0.42 | _tx_thread_stack_error_handler 0.40 | `freertos-kernel:vPortExitCritical` (0.03, 0) |
| `0xa824` | 90 | 56 | - | xQueueGiveMutexRecursive 0.42 | z_impl_k_thread_create 0.44 | _tx_semaphore_ceiling_put 0.36 | `zephyr:z_impl_k_thread_create` (0.02, 0) |
| `0xa978` | 24 | 23 | - | uxTaskResetEventItemValue 0.50 | z_swap_irqlock 0.46 | _txe_thread_info_get 0.42 | `freertos-kernel:uxTaskResetEventItemValue` (0.04, 5) |
| `0xa9a4` | 36 | 17 | CAND | uxTaskPriorityGet 0.52 | z_impl_device_init 0.64 | _tx_thread_stack_error_handler 0.43 | `zephyr:z_impl_device_init` (0.12, 5) |
| `0xa9cc` | 266 | 150 | - | xQueueSemaphoreTake 0.35 | z_add_timeout 0.32 | _tx_mutex_delete 0.32 | `freertos-kernel:xQueueSemaphoreTake` (0.00, 5) |
| `0xaaf0` | 126 | 84 | - | xTaskDelayUntil 0.40 | z_impl_k_condvar_broadcast 0.37 | _tx_thread_secure_mode_stack_initialize 0.35 | `freertos-kernel:xTaskDelayUntil` (0.01, 0) |
| `0xab78` | 444 | 238 | - | prvTimerTask 0.32 | register_events 0.30 | _tx_byte_pool_search 0.28 | `littlefs:lfs_fs_traverse_` (0.00, 3) |
| `0xad4c` | 40 | 27 | - | uxTaskGetStackHighWaterMark 0.43 | arm_m_must_switch 0.42 | _tx_timer_activate 0.42 | `mcux-sdk:FLEXCOMM_GetInstance` (0.00, 0) |
| `0xad78` | 230 | 115 | - | xQueueReceive 0.38 | k_mbox_get 0.37 | _tx_byte_allocate 0.33 | `littlefs:lfs_dir_split` (0.01, 0) |
| `0xaed8` | 216 | 107 | - | xStreamBufferReceive 0.40 | k_heap_realloc 0.40 | _tx_thread_secure_mode_stack_allocate 0.34 | `zephyr:k_heap_realloc` (0.01, 2) |
| `0xaff8` | 62 | 32 | - | xTimerPendFunctionCallFromISR 0.38 | z_pend_thread 0.43 | _tx_mutex_thread_release 0.37 | `mcux-sdk:SPI_GetConfig` (0.02, 0) |
| `0xb040` | 42 | 26 | CAND | vTaskPlaceOnEventList 0.55 | z_fatal_error 0.54 | _txe_timer_change 0.43 | `mcux-sdk:FLEXCOMM_GetInstance` (0.00, 0) |
| `0xb1c8` | 94 | 62 | - | xTaskGetStaticBuffers 0.39 | add_to_waitq_locked 0.40 | _tx_timer_system_deactivate 0.37 | `zephyr:add_to_waitq_locked` (0.02, 1) |
| `0xb2f4` | 102 | 58 | - | prvProcessExpiredTimer 0.40 | k_work_queue_run 0.42 | _txe_block_pool_info_get 0.36 | `zephyr:k_work_queue_run` (0.02, 0) |
| `0xb364` | 178 | 89 | - | xStreamBufferReceiveFromISR 0.39 | k_work_queue_start 0.36 | _tx_timer_create 0.33 | `freertos-kernel:xStreamBufferReceiveFromISR` (0.02, 2) |
| `0xb42c` (storage_kv_write_dispatch) | 64 | 32 | - | prvProcessExpiredTimer 0.49 | z_impl_k_condvar_wait 0.50 | _txe_thread_secure_stack_allocate 0.42 | `zephyr:z_impl_k_condvar_wait` (0.01, 5) |
| `0xb474` | 22 | 16 | CAND | vTaskInternalSetTimeOutState 0.62 | k_work_init 0.64 | _tx_thread_schedule 0.45 | `zephyr:k_work_init` (0.00, 0) |
| `0xb528` | 106 | 70 | - | ulTaskGenericNotifyTake 0.42 | z_timeout_expires 0.40 | _tx_thread_shell_entry 0.39 | `freertos-kernel:ulTaskGenericNotifyTake` (0.02, 0) |
| `0xb5c8` | 138 | 79 | - | prvSampleTimeNow 0.45 | k_mbox_get 0.43 | _tx_thread_initialize 0.40 | `littlefs:lfs_bd_crc` (0.04, 0) |
| `0xb660` | 100 | 66 | - | xTaskDelayUntil 0.48 | z_timeout_remaining 0.49 | _txe_thread_reset 0.46 | `zephyr:z_timeout_remaining` (0.01, 0) |
| `0xb6d0` | 50 | 28 | - | vTaskPlaceOnEventList 0.52 | z_impl_k_thread_create 0.48 | _tx_initialize_kernel_enter 0.39 | `freertos-kernel:vTaskPlaceOnEventList` (0.03, 0) |
| `0xb70c` | 182 | 89 | - | prvReadMessageFromBuffer 0.41 | z_heap_alloc_helper 0.43 | _tx_block_pool_delete 0.38 | `littlefs:lfs_bd_cmp` (0.03, 0) |
| `0xb7c8` | 306 | 143 | - | xStreamBufferReceive 0.40 | k_heap_realloc 0.39 | _tx_block_pool_create 0.32 | `freertos-kernel:xStreamBufferReceive` (0.00, 6) |
| `0xb900` | 16 | 10 | CAND | uxQueueMessagesWaiting 0.63 | k_heap_alloc 0.67 | _tx_thread_stack_error_handler 0.57 | `zephyr:k_heap_alloc` (0.00, 0) |
| `0xb914` | 98 | 53 | - | prvReadBytesFromBuffer 0.47 | k_mbox_put 0.41 | _tx_semaphore_put 0.34 | `littlefs:lfs_bd_crc` (0.02, 0) |
| `0xb990` | 36 | 16 | CAND | xQueueCreateMutex 0.69 | k_heap_aligned_alloc 0.69 | _tx_misra_memset 0.67 | `zephyr:k_heap_aligned_alloc` (0.00, 0) |
| `0xb9b8` | 60 | 37 | - | eTaskGetState 0.43 | z_timeout_expires 0.40 | _txe_byte_allocate 0.38 | `freertos-kernel:eTaskGetState` (0.00, 0) |
| `0xba14` | 70 | 43 | - | xQueueTakeMutexRecursive 0.37 | k_event_post_internal 0.37 | _tx_mutex_thread_release 0.35 | `mcux-sdk:FLEXCOMM_Init` (0.02, 8) |
| `0xbad0` | 146 | 78 | - | vListInsert 0.30 | cancel_sync_locked 0.34 | _tx_block_pool_create 0.27 | `mcux-sdk:SCTIMER_Init` (0.01, 0) |
| `0xbb64` | 36 | 15 | CAND | vTaskPlaceOnEventList 0.55 | elapsed 0.56 | _tx_thread_stack_error_handler 0.46 | `zephyr:elapsed` (0.01, 0) |
| `0xbb80` | 74 | 37 | - | prvWriteBytesToBuffer 0.38 | k_work_queue_run 0.36 | _tx_semaphore_put 0.27 | `littlefs:lfs_bd_crc` (0.03, 0) |
| `0xbbfc` | 88 | 62 | - | - | - | - | `mcux-sdk:I2C_PendingStatusWait` (0.42, 10) |
| `0xbc58` | 100 | 76 | - | - | - | - | `mcux-sdk:I2C_PendingStatusWait` (0.06, 1) |
| `0xbcc0` | 114 | 88 | - | - | - | - | `mcux-sdk:POWER_EnterLowPower` (0.02, 16) |
| `0xbd38` | 272 | 149 | - | xStreamBufferReceive 0.34 | z_impl_k_msgq_get 0.33 | _txe_timer_create 0.31 | `mcux-sdk:USART_RTOS_Receive` (0.00, 7) |
| `0xbe74` | 20 | 15 | HIGH | xQueueCreateMutex 0.43 | z_arm_interrupt_init 0.97 | _txe_block_pool_prioritize 0.38 | `zephyr:z_arm_interrupt_init` (0.43, 12) |
| `0xbe8c` | 74 | 32 | - | PendSV_Handler 0.39 | idle 0.38 | _txe_block_pool_info_get 0.35 | `freertos-kernel:PendSV_Handler` (0.01, 0) |
| `0xbee0` | 36 | 23 | - | prvProcessExpiredTimer 0.36 | idle 0.41 | _txe_semaphore_get 0.42 | `threadx:_txe_semaphore_get` (0.01, 0) |
| `0xbf0c` | 44 | 29 | CAND | uxTaskResetEventItemValue 0.48 | z_swap_irqlock 0.67 | _tx_thread_time_slice_change 0.38 | `zephyr:z_swap_irqlock` (0.13, 4) |
| `0xbf44` | 140 | 69 | HIGH | vTaskPlaceOnEventListRestricted 0.33 | z_arm_pendsv 0.60 | _tx_semaphore_info_get 0.36 | `zephyr:z_arm_pendsv` (0.22, 17) |
| `0xbfdc` | 32 | 15 | HIGH | vPortSVCHandler_C 0.58 | z_arm_svc 0.97 | SVC_Handler 0.76 | `zephyr:z_arm_svc` (0.20, 2) |
| `0xbffc` | 34 | 19 | - | - | z_arm_interrupt_init 0.35 | - | `zephyr:z_arm_interrupt_init` (0.35, 19) |
| `0xc024` | 24 | 16 | CAND | vTaskMissedYield 0.43 | arm_irq_enable 0.83 | - | `zephyr:arm_irq_enable` (0.21, 7) |
| `0xc040` | 92 | 36 | - | - | z_impl_k_thread_create 0.35 | - | `mcux-sdk:SystemInit` (0.09, 20) |
| `0xc09c` | 60 | 34 | HIGH | uxListRemove 0.46 | arch_new_thread 0.85 | _tx_event_flags_info_get 0.37 | `zephyr:arch_new_thread` (0.39, 40) |
| `0xc0dc` | 70 | 30 | - | - | z_impl_k_thread_suspend 0.49 | - | `zephyr:z_impl_k_thread_suspend` (0.12, 0) |
| `0xc128` | 72 | 31 | - | PendSV_Handler 0.43 | arm_m_must_switch 0.46 | _tx_semaphore_info_get 0.38 | `zephyr:arm_m_must_switch` (0.03, 0) |
| `0xc198` | 30 | 15 | - | xTaskCatchUpTicks 0.48 | z_fatal_error 0.48 | _tx_thread_stack_error_handler 0.38 | `littlefs:lfs_fs_size_` (0.02, 0) |
| `0xc1c0` | 40 | 25 | CAND | xTimerPendFunctionCall 0.61 | z_impl_k_queue_alloc_append 0.58 | _txe_block_pool_info_get 0.44 | `freertos-kernel:xTimerPendFunctionCall` (0.02, 0) |
| `0xc1f8` | 48 | 29 | - | - | z_impl_k_msgq_get_attrs 0.33 | - | `mcux-sdk:USART_Enable9bitMode` (0.04, 0) |
| `0xc22c` | 328 | 153 | - | vTaskPrioritySet 0.29 | z_impl_k_msgq_get 0.31 | _txe_block_pool_create 0.30 | `littlefs:lfs_fs_traverse_` (0.00, 0) |
| `0xc3b8` | 170 | 95 | - | xTaskResumeFromISR 0.35 | k_queue_append_list 0.36 | _tx_event_flags_cleanup 0.33 | `zephyr:k_queue_append_list` (0.01, 6) |
| `0xc470` | 226 | 139 | - | xTaskAbortDelay 0.38 | z_timer_expiration_handler 0.33 | _tx_byte_pool_search 0.36 | `freertos-kernel:xTaskAbortDelay` (0.01, 0) |
| `0xc5d0` | 42 | 21 | CAND | xPortStartScheduler 0.57 | k_event_post_internal 0.56 | _txe_semaphore_info_get 0.45 | `freertos-kernel:xPortStartScheduler` (0.01, 0) |
| `0xc620` | 248 | 136 | - | xStreamBufferSend 0.35 | sys_clock_announce_locked 0.35 | _tx_timer_initialize 0.41 | `threadx:_tx_timer_initialize` (0.01, 0) |
| `0xc748` | 34 | 24 | CAND | eTaskGetState 0.53 | arm_m_must_switch 0.54 | _txe_thread_delete 0.53 | `mcux-sdk:SCTIMER_IncreaseState` (0.01, 0) |
| `0xc7ac` (vfs_path_mount_resolve) | 140 | 74 | - | xQueueGenericSendFromISR 0.45 | z_sched_yield 0.44 | _tx_semaphore_create 0.42 | `freertos-kernel:xQueueGenericSendFromISR` (0.01, 0) |
| `0xc9ac` | 188 | 107 | - | vTaskDelete 0.40 | z_sched_yield 0.42 | _tx_event_flags_delete 0.35 | `zephyr:z_sched_yield` (0.01, 2) |
| `0xcabc` | 20 | 14 | CAND | xStreamBufferIsEmpty 0.56 | z_timeout_q_first 0.52 | _txe_block_release 0.57 | `threadx:_txe_block_release` (0.01, 0) |
| `0xcae0` | 32 | 22 | CAND | uxTaskPriorityGetFromISR 0.59 | k_work_poll_init 0.47 | _tx_initialize_kernel_setup 0.49 | `freertos-kernel:uxTaskPriorityGetFromISR` (0.00, 0) |
| `0xcb08` | 22 | 15 | - | pcTaskGetName 0.31 | - | - | `mcux-sdk:SCTIMER_IncreaseState` (0.05, 0) |
| `0xcb44` | 164 | 86 | - | xTaskCreate 0.44 | k_heap_realloc 0.42 | _tx_thread_shell_entry 0.35 | `mcux-sdk:I2C_RTOS_Init` (0.02, 5) |
| `0xcbf0` | 100 | 53 | - | xTaskDelayUntil 0.46 | k_queue_unique_append 0.47 | _tx_initialize_kernel_enter 0.44 | `mcux-sdk:I2C_RTOS_Init` (0.00, 0) |
| `0xcc58` | 52 | 25 | - | vEventGroupDelete 0.53 | z_work_submit_to_queue 0.52 | _tx_initialize_kernel_enter 0.44 | `freertos-kernel:vEventGroupDelete` (0.01, 1) |
| `0xcc90` | 350 | 188 | - | xStreamBufferSend 0.37 | sys_clock_announce_locked 0.35 | _txe_thread_create 0.39 | `threadx:_txe_thread_create` (0.02, 9) |
| `0xce04` | 38 | 21 | - | xEventGroupClearBitsFromISR 0.47 | arm_m_must_switch 0.48 | _tx_misra_thread_stack_check 0.45 | `mcux-sdk:FLEXCOMM_SetIRQHandler` (0.01, 0) |
| `0xce30` | 38 | 21 | - | xEventGroupClearBitsFromISR 0.47 | k_work_flush 0.45 | _tx_misra_thread_stack_check 0.45 | `littlefs:lfs_dir_commit_commit` (0.00, 0) |
| `0xd044` | 38 | 26 | CAND | vTaskSetTimeOutState 0.47 | cancel_sync_locked 0.60 | _tx_timer_system_deactivate 0.41 | `zephyr:cancel_sync_locked` (0.09, 0) |
| `0xd10c` | 48 | 29 | - | uxTaskPriorityGetFromISR 0.42 | sys_clock_tick_get 0.43 | _txe_semaphore_info_get 0.35 | `zephyr:sys_clock_tick_get` (0.02, 0) |
| `0xd140` | 122 | 73 | - | prvProcessExpiredTimer 0.38 | k_mbox_put 0.35 | _txe_semaphore_get 0.31 | `mcux-sdk:I2C_RTOS_Transfer` (0.02, 3) |
| `0xd1c8` | 42 | 28 | - | xStreamBufferSetTriggerLevel 0.36 | arm_m_iciit_check 0.43 | _txe_thread_priority_change 0.37 | `zephyr:arm_m_iciit_check` (0.04, 0) |
| `0xd298` | 408 | 260 | - | xTaskGenericNotify 0.31 | submit_to_queue_locked 0.28 | _tx_byte_pool_search 0.28 | `mcux-sdk:NOTIFIER_SwitchConfig` (0.01, 3) |
| `0xd444` | 80 | 50 | - | xQueuePeekFromISR 0.48 | z_impl_k_msgq_alloc_init 0.47 | _tx_thread_shell_entry 0.35 | `freertos-kernel:xQueuePeekFromISR` (0.01, 0) |
| `0xd4a0` | 34 | 24 | - | prvCopyDataFromQueue 0.52 | z_impl_k_thread_name_set 0.47 | _tx_thread_secure_stack_context_save 0.41 | `freertos-kernel:prvCopyDataFromQueue` (0.05, 0) |
| `0xd4c8` | 222 | 136 | - | xTaskGenericNotify 0.31 | put_msg_in_queue 0.30 | _tx_thread_secure_mode_stack_initialize 0.25 | `littlefs:lfs_bd_flush` (0.01, 2) |
| `0xd5b0` | 56 | 35 | - | prvCopyDataFromQueue 0.42 | k_queue_merge_slist 0.42 | _tx_thread_secure_stack_context_save 0.40 | `littlefs:lfs_dir_getgstate` (0.04, 0) |
| `0xd6ac` | 110 | 73 | - | - | wait_for 0.31 | - | `zephyr:wait_for` (0.02, 5) |
| `0xd720` | 86 | 57 | - | xTaskCheckForTimeOut 0.32 | create_free_list 0.35 | _tx_semaphore_put 0.33 | `zephyr:create_free_list` (0.01, 4) |
| `0xd77c` | 62 | 40 | - | xQueueCreateCountingSemaphoreStatic 0.40 | z_impl_k_msgq_alloc_init 0.45 | _tx_thread_secure_mode_stack_free 0.38 | `zephyr:z_impl_k_msgq_alloc_init` (0.01, 3) |
| `0xd7e0` | 192 | 118 | - | vTaskDelete 0.34 | queue_insert 0.32 | _txe_byte_pool_create 0.36 | `threadx:_txe_byte_pool_create` (0.00, 0) |
| `0xd8a4` | 110 | 71 | - | vPortConfigureInterruptPriorities 0.25 | create_free_list 0.29 | - | `zephyr:create_free_list` (0.01, 4) |
| `0xd918` | 46 | 28 | - | - | k_work_poll_cancel 0.38 | - | `mcux-sdk:SCTIMER_IncreaseState` (0.00, 0) |
| `0xd958` | 38 | 23 | - | - | - | - | - |
| `0xd984` | 16 | 11 | CAND | xEventGroupClearBitsFromISR 0.80 | z_thread_malloc 0.74 | _tx_misra_memset 0.53 | `freertos-kernel:xEventGroupClearBitsFromISR` (0.06, 0) |
| `0xd9e8` | 94 | 54 | - | xStreamBufferIsFull 0.28 | - | - | `freertos-kernel:xStreamBufferIsFull` (0.01, 0) |
| `0xda4c` | 142 | 68 | - | xTaskCreate 0.41 | z_impl_k_poll 0.40 | _tx_thread_terminate 0.33 | `freertos-kernel:xTaskCreate` (0.00, 0) |
| `0xdae4` | 952 | 522 | - | xTaskIncrementTick 0.32 | register_events 0.34 | _tx_queue_receive 0.31 | `zephyr:register_events` (0.01, 23) |
| `0xdeb4` | 56 | 36 | - | xTimerPendFunctionCallFromISR 0.39 | k_mem_slab_init 0.35 | - | `freertos-kernel:xTimerPendFunctionCallFromISR` (0.00, 0) |
| `0xdf08` | 96 | 42 | - | xTaskCreateStatic 0.41 | z_impl_k_condvar_wait 0.46 | _tx_thread_shell_entry 0.34 | `zephyr:z_impl_k_condvar_wait` (0.02, 5) |
| `0xdf6c` | 196 | 107 | - | eTaskGetState 0.37 | z_timeout_expires 0.30 | _tx_timer_info_get 0.30 | `freertos-kernel:eTaskGetState` (0.03, 0) |
| `0xe010` | 82 | 44 | - | prvReadMessageFromBuffer 0.43 | k_event_post_internal 0.43 | _txe_thread_info_get 0.38 | `littlefs:lfs_dir_find_match` (0.02, 0) |
| `0xe0b0` | 460 | 277 | - | prvTimerTask 0.38 | z_thread_prio_set 0.37 | _tx_queue_front_send 0.35 | `littlefs:lfs_dir_find` (0.00, 0) |
| `0xe9dc` | 178 | 110 | - | xTaskAbortDelay 0.31 | k_thread_state_str 0.34 | _tx_block_pool_create 0.33 | `zephyr:k_thread_state_str` (0.01, 5) |
| `0xeaec` | 22 | 15 | - | eTaskGetState 0.48 | z_timeout_wait_inflight_spin 0.40 | _txe_semaphore_prioritize 0.38 | `freertos-kernel:eTaskGetState` (0.01, 0) |
| `0xeb14` (kscan_adc_init) | 624 | 340 | - | xTaskIncrementTick 0.32 | z_thread_prio_set 0.32 | _tx_thread_system_suspend 0.31 | `mcux-sdk:I2C_SlaveTransferHandleIRQ` (0.00, 19) |
| `0xeb38` | 26 | 18 | - | vTaskDelay 0.47 | z_impl_k_thread_name_set 0.54 | _txe_queue_send_notify 0.50 | `zephyr:z_impl_k_thread_name_set` (0.04, 0) |
| `0xeb58` | 40 | 26 | - | vTaskPlaceOnEventList 0.50 | arm_m_must_switch 0.51 | _txe_queue_info_get 0.45 | `zephyr:arm_m_must_switch` (0.01, 0) |
| `0xeb88` | 26 | 21 | CAND | xTaskGetCurrentTaskHandleForCore 0.60 | k_can_yield 0.61 | _txe_thread_delete 0.48 | `zephyr:k_can_yield` (0.01, 0) |
| `0xec80` | 68 | 45 | - | xTimerGenericCommandFromISR 0.47 | move_current_to_end_of_prio_q 0.38 | _tx_initialize_kernel_enter 0.41 | `freertos-kernel:xTimerGenericCommandFromISR` (0.00, 0) |
| `0xed04` | 70 | 32 | - | xTaskCatchUpTicks 0.52 | sys_clock_tick_get 0.41 | _tx_initialize_kernel_enter 0.43 | `freertos-kernel:xTaskCatchUpTicks` (0.02, 0) |
| `0xed58` | 232 | 116 | - | prvAddNewTaskToReadyList 0.35 | z_impl_k_msgq_get 0.34 | _tx_timer_deactivate 0.35 | `freertos-kernel:prvAddNewTaskToReadyList` (0.00, 2) |
| `0xee90` | 202 | 135 | - | vTaskDelete 0.33 | unpend_all 0.33 | _tx_timer_deactivate 0.33 | `littlefs:lfs_fs_mkconsistent` (0.00, 10) |
| `0xef60` | 236 | 133 | - | xQueueSemaphoreTake 0.33 | register_events 0.32 | _tx_thread_stack_analyze 0.33 | `freertos-kernel:xQueueSemaphoreTake` (0.00, 3) |
| `0xf07c` | 94 | 59 | - | xStreamBufferReceiveFromISR 0.48 | z_impl_device_get_binding 0.49 | _txe_thread_reset 0.41 | `mcux-sdk:SPI_RTOS_Transfer` (0.02, 0) |
| `0xf0e0` | 440 | 267 | - | xQueuePeek 0.36 | register_events 0.34 | _txe_thread_create 0.33 | `littlefs:lfs_fs_traverse_` (0.01, 10) |
| `0xf29c` | 280 | 167 | - | xQueueSemaphoreTake 0.37 | queue_insert 0.34 | _tx_timer_deactivate 0.33 | `littlefs:lfs_fs_traverse_` (0.01, 5) |
| `0xf3b8` (CLOCK_AttachClk) | 112 | 69 | HIGH | xEventGroupWaitBits 0.21 | create_free_list 0.24 | - | `mcux-sdk:CLOCK_AttachClk` (0.15, 31) |
| `0xf42c` (CLOCK_SetupFROClocking) | 98 | 61 | HIGH | vTaskPlaceOnUnorderedEventList 0.37 | mbox_get_walk_op 0.35 | _tx_event_flags_cleanup 0.34 | `mcux-sdk:CLOCK_SetupFROClocking` (0.26, 63) |
| `0xf4a0` (CLOCK_SetFLASHAccessCyclesForFreq) | 220 | 139 | HIGH | vTaskPrioritySet 0.31 | z_impl_k_mutex_unlock 0.29 | _txe_thread_create 0.36 | `mcux-sdk:CLOCK_SetFLASHAccessCyclesForFreq` (0.51, 171) |
| `0xf5ac` (CLOCK_SetupExtClocking) | 52 | 32 | HIGH | vTaskPlaceOnUnorderedEventList 0.43 | arm_m_iciit_check 0.43 | _txe_thread_info_get 0.46 | `mcux-sdk:CLOCK_SetupExtClocking` (0.39, 44) |
| `0xf604` | 20 | 11 | CAND | xQueueIsQueueFullFromISR 0.45 | z_timeout_q_first 0.50 | - | `mcux-sdk:CLOCK_GetFro1MFreq` (0.24, 17) |
| `0xf61c` (CLOCK_GetExtClkFreq) | 16 | 12 | CAND | xTaskGetTickCount 0.59 | sys_clock_tick_get_32 0.59 | _tx_thread_identify 0.50 | `mcux-sdk:CLOCK_GetExtClkFreq` (0.08, 11) |
| `0xf634` | 16 | 11 | CAND | xQueueIsQueueFullFromISR 0.45 | z_timeout_q_first 0.50 | - | `mcux-sdk:CLOCK_GetFroHfFreq` (0.18, 15) |
| `0xf680` (CLOCK_GetOsc32KFreq) | 48 | 30 | HIGH | - | - | - | `mcux-sdk:CLOCK_GetOsc32KFreq` (0.50, 37) |
| `0xf6b4` (CLOCK_GetCoreSysClkFreq) | 80 | 39 | HIGH | - | - | _txe_byte_allocate 0.38 | `mcux-sdk:CLOCK_GetCoreSysClkFreq` (0.46, 32) |
| `0xf76c` (CLOCK_GetFlexCommInputClock) | 94 | 41 | CAND | xTaskCatchUpTicks 0.37 | k_work_queue_run 0.28 | _tx_mutex_thread_release 0.35 | `mcux-sdk:CLOCK_GetFlexCommInputClock` (0.02, 21) |
| `0xf7dc` (CLOCK_GetHsLspiClkFreq) | 102 | 40 | CAND | vTaskDelay 0.34 | create_free_list 0.30 | _tx_mutex_thread_release 0.30 | `mcux-sdk:CLOCK_GetHsLspiClkFreq` (0.13, 22) |
| `0xf840` (CLOCK_GetCTimerClkFreq) | 52 | 23 | CAND | xTaskCatchUpTicks 0.30 | z_timeout_wait_inflight_spin 0.35 | _txe_thread_priority_change 0.35 | `mcux-sdk:CLOCK_GetCTimerClkFreq` (0.38, 18) |
| `0xf884` (CLOCK_GetFreq) | 220 | 88 | HIGH | prvSampleTimeNow 0.32 | move_current_to_end_of_prio_q 0.29 | _tx_thread_sleep 0.29 | `mcux-sdk:CLOCK_GetFreq` (0.17, 9) |
| `0xf8fc` | 40 | 16 | CAND | - | - | _txe_block_release 0.40 | `mcux-sdk:CLOCK_GetPLL0InClockRate` (0.06, 14) |
| `0xf92c` | 198 | 112 | CAND | prvAddCurrentTaskToDelayedList 0.33 | k_mbox_get 0.33 | _tx_timer_initialize 0.35 | `mcux-sdk:CLOCK_SetPLL0Freq` (0.10, 162) |
| `0xfa08` (CLOCK_EnableUsbhs0PhyPllClock) | 220 | 115 | HIGH | vTaskRemoveFromUnorderedEventList 0.32 | work_flush_locked 0.29 | _tx_timer_initialize 0.36 | `mcux-sdk:CLOCK_EnableUsbhs0PhyPllClock` (0.41, 184) |
| `0xfb00` | 42 | 27 | CAND | xTimerPendFunctionCallFromISR 0.30 | - | - | `mcux-sdk:CLOCK_EnableUsbhs0DeviceClock` (0.04, 44) |
| `0xfc60` | 390 | 221 | - | xTaskResumeAll 0.27 | - | _txe_thread_create 0.27 | `mcux-sdk:CLOCK_GetHsLspiClkFreq` (0.00, 91) |
| `0xfcd0` | 28 | 15 | CAND | xPortStartScheduler 0.53 | z_arm_interrupt_init 0.55 | _txe_event_flags_info_get 0.48 | `mcux-sdk:SDK_DelayAtLeastUs` (0.27, 0) |
| `0xfcf0` (GetOsc32KFreq) | 48 | 30 | HIGH | - | - | - | `mcux-sdk:CLOCK_GetOsc32KFreq` (0.50, 37) |
| `0xfd24` (SystemCoreClockUpdate) | 610 | 334 | HIGH | - | - | - | `mcux-sdk:SystemCoreClockUpdate` (0.43, 368) |
| `0xffb4` (SystemInit) | 70 | 39 | HIGH | vTaskPlaceOnUnorderedEventList 0.44 | z_impl_k_thread_create 0.41 | _txe_thread_info_get 0.44 | `mcux-sdk:SystemInit` (0.39, 37) |
| `0x10060` | 24 | 16 | CAND | xQueueIsQueueFullFromISR 0.52 | z_impl_k_is_preempt_thread 0.57 | _txe_block_pool_prioritize 0.50 | `zephyr:z_impl_k_is_preempt_thread` (0.05, 0) |
| `0x1007c` | 64 | 38 | - | vTaskPlaceOnUnorderedEventList 0.47 | k_event_post_internal 0.40 | _tx_mutex_thread_release 0.46 | `mcux-sdk:FLEXCOMM_Init` (0.05, 8) |
| `0x100c8` | 42 | 25 | - | xQueueCreateMutex 0.47 | z_impl_k_queue_alloc_append 0.42 | _tx_initialize_kernel_setup 0.42 | `freertos-kernel:xQueueCreateMutex` (0.01, 0) |
| `0x100f8` | 96 | 59 | - | xTaskCreateStatic 0.43 | k_queue_remove 0.36 | _tx_timer_create 0.36 | `mcux-sdk:I2C_MasterTransferCreateHandle` (0.03, 5) |
| `0x10164` | 52 | 29 | - | xQueueTakeMutexRecursive 0.54 | k_heap_alloc 0.51 | _txe_semaphore_info_get 0.46 | `freertos-kernel:xQueueTakeMutexRecursive` (0.03, 0) |
| `0x1019c` | 126 | 71 | - | xStreamBufferSendFromISR 0.36 | k_mbox_get 0.38 | _tx_thread_secure_mode_stack_initialize 0.29 | `zephyr:k_mbox_get` (0.02, 5) |
| `0x10220` | 200 | 120 | - | prvAddCurrentTaskToDelayedList 0.35 | k_mbox_get 0.33 | _txe_timer_create 0.33 | `mcux-sdk:USART_RTOS_Receive` (0.00, 0) |
| `0x102ec` | 36 | 21 | - | prvCopyDataFromQueue 0.36 | - | _tx_thread_secure_stack_context_restore 0.36 | `mcux-sdk:GPIO_PortInit` (0.14, 3) |
| `0x10318` | 96 | 57 | - | xTimerGenericCommandFromISR 0.40 | k_work_reschedule_for_queue 0.40 | _tx_semaphore_put 0.32 | `freertos-kernel:xTimerGenericCommandFromISR` (0.00, 0) |
| `0x10384` | 66 | 44 | - | vTaskPlaceOnEventListRestricted 0.39 | k_mem_slab_init 0.40 | _tx_event_flags_create 0.35 | `zephyr:k_mem_slab_init` (0.01, 5) |
| `0x10408` (SCTIMER_Init) | 154 | 115 | HIGH | vTaskRemoveFromUnorderedEventList 0.36 | queue_insert 0.33 | _tx_thread_initialize 0.35 | `mcux-sdk:SCTIMER_Init` (0.45, 37) |
| `0x104c4` (SCTIMER_CreateAndScheduleEvent) | 252 | 165 | HIGH | xTaskGenericNotifyWait 0.36 | queue_insert 0.33 | _tx_byte_pool_search 0.32 | `mcux-sdk:SCTIMER_CreateAndScheduleEvent` (0.45, 59) |
| `0x105d0` (SCTIMER_SetupPwm) | 380 | 215 | HIGH | prvAddCurrentTaskToDelayedList 0.35 | queue_insert 0.37 | _tx_thread_system_resume 0.32 | `mcux-sdk:SCTIMER_SetupPwm` (0.46, 129) |
| `0x10750` (SCTIMER_IncreaseState) | 18 | 16 | HIGH | vTaskSuspendAll 0.56 | z_timeout_q_first 0.56 | - | `mcux-sdk:SCTIMER_IncreaseState` (0.44, 3) |
| `0x10774` | 22 | 15 | CAND | prvTaskExitError 0.54 | z_arm_interrupt_init 0.55 | _txe_queue_flush 0.46 | `mcux-sdk:FLEXCOMM_GetInstance` (0.02, 0) |
| `0x10790` (FLEXCOMM_Init) | 116 | 67 | HIGH | xTaskCheckForTimeOut 0.36 | z_thread_alloc_helper 0.33 | _txe_thread_preemption_change 0.32 | `mcux-sdk:FLEXCOMM_Init` (0.43, 48) |
| `0x10820` | 40 | 27 | - | vEventGroupDelete 0.39 | - | _txe_semaphore_info_get 0.32 | `freertos-kernel:vEventGroupDelete` (0.03, 0) |
| `0x1084c` | 42 | 22 | CAND | xQueuePeekFromISR 0.55 | k_mbox_data_get 0.50 | _txe_event_flags_info_get 0.40 | `freertos-kernel:xQueuePeekFromISR` (0.02, 0) |
| `0x10880` | 42 | 22 | CAND | xQueuePeekFromISR 0.60 | k_mbox_data_get 0.50 | _txe_semaphore_ceiling_put 0.41 | `freertos-kernel:xQueuePeekFromISR` (0.07, 0) |
| `0x108c4` | 30 | 16 | - | SysTick_Handler 0.53 | k_work_poll_submit 0.50 | _txe_block_pool_info_get 0.47 | `freertos-kernel:SysTick_Handler` (0.02, 0) |
| `0x108e8` | 30 | 16 | - | SysTick_Handler 0.53 | k_work_poll_submit 0.50 | _txe_block_pool_info_get 0.47 | `freertos-kernel:SysTick_Handler` (0.03, 0) |
| `0x1090c` | 36 | 19 | - | xEventGroupSetBitsFromISR 0.52 | k_work_poll_submit 0.52 | _tx_misra_memset 0.44 | `freertos-kernel:xEventGroupSetBitsFromISR` (0.02, 0) |
| `0x10988` | 42 | 32 | - | xStreamBufferSetTriggerLevel 0.38 | poller_prio_cmp 0.35 | - | `mcux-sdk:CLOCK_u8OscCapConvert` (0.05, 0) |
| `0x109b8` | 120 | 64 | - | xQueueGiveFromISR 0.33 | z_msgq_cleanup 0.38 | _tx_thread_wait_abort 0.30 | `zephyr:z_msgq_cleanup` (0.01, 0) |
| `0x10a38` | 94 | 48 | - | - | k_thread_state_str 0.28 | - | `littlefs:lfs_alloc_lookahead` (0.06, 0) |
| `0x10aa0` | 146 | 94 | - | prvSampleTimeNow 0.37 | z_handle_obj_poll_events_all 0.38 | _tx_thread_initialize 0.40 | `threadx:_tx_thread_initialize` (0.02, 4) |
| `0x10c10` (lfs_dir_getslice) | 286 | 149 | HIGH | xStreamBufferReceive 0.34 | z_impl_k_msgq_get 0.36 | _txe_block_pool_create 0.33 | `littlefs:lfs_dir_getslice` (0.49, 51) |
| `0x10d34` (lfs_dir_getgstate) | 42 | 24 | HIGH | xTimerGenericCommandFromISR 0.59 | z_impl_k_thread_create 0.53 | _txe_event_flags_info_get 0.51 | `littlefs:lfs_dir_getgstate` (0.33, 13) |
| `0x10d68` (lfs_dir_getinfo) | 128 | 79 | HIGH | prvSampleTimeNow 0.39 | z_impl_k_stack_pop 0.38 | _tx_thread_wait_abort 0.36 | `littlefs:lfs_dir_getinfo` (0.55, 35) |
| `0x10df4` (lfs_dir_fetchmatch) | 1018 | 544 | HIGH | xTaskIncrementTick 0.30 | register_events 0.33 | _tx_mutex_put 0.31 | `littlefs:lfs_dir_fetchmatch` (0.25, 160) |
| `0x111fc` (lfs_fs_parent) | 110 | 59 | HIGH | xQueueGenericCreateStatic 0.41 | z_impl_k_condvar_wait 0.40 | _tx_semaphore_put 0.35 | `littlefs:lfs_fs_parent` (0.17, 15) |
| `0x11278` (lfs_dir_find) | 312 | 165 | HIGH | xTaskGenericNotifyWait 0.37 | k_heap_realloc 0.37 | _txe_thread_create 0.34 | `littlefs:lfs_dir_find` (0.25, 43) |
| `0x113c8` (lfs_dir_traverse) | 646 | 337 | HIGH | xTaskIncrementTick 0.34 | register_events 0.32 | _tx_queue_receive 0.34 | `littlefs:lfs_dir_traverse` (0.42, 299) |
| `0x1165c` (lfs_dir_getread) | 192 | 95 | HIGH | xStreamBufferSendFromISR 0.39 | z_impl_k_stack_push 0.38 | _tx_timer_deactivate 0.36 | `littlefs:lfs_dir_getread` (0.24, 27) |
| `0x11720` (lfs_file_flushedread) | 210 | 120 | HIGH | xTaskResumeFromISR 0.36 | z_impl_k_msgq_put_front 0.35 | _txe_timer_create 0.35 | `littlefs:lfs_file_flushedread` (0.45, 71) |
| `0x117f8` (lfs_fs_traverse_) | 318 | 172 | HIGH | xQueueReceive 0.41 | k_heap_realloc 0.39 | _txe_block_pool_create 0.36 | `littlefs:lfs_fs_traverse_` (0.34, 54) |
| `0x11944` | 194 | 133 | - | vTaskPrioritySet 0.38 | z_impl_k_msgq_get 0.36 | _tx_queue_delete 0.35 | `littlefs:lfs_alloc` (0.06, 67) |
| `0x11a0c` | 24 | 12 | CAND | prvTaskExitError 0.61 | k_work_cancel_delayable 0.56 | _tx_thread_stack_error_handler 0.41 | `littlefs:lfs_fs_size_` (0.29, 0) |
| `0x11a28` (lfs_file_relocate) | 228 | 121 | HIGH | xStreamBufferSend 0.37 | put_msg_in_queue 0.36 | _tx_byte_allocate 0.35 | `littlefs:lfs_file_relocate` (0.53, 73) |
| `0x11b10` (lfs_dir_compact) | 478 | 236 | HIGH | xQueueSemaphoreTake 0.36 | work_queue_main 0.33 | _tx_event_flags_set 0.32 | `littlefs:lfs_dir_compact` (0.46, 80) |
| `0x11d00` (lfs_dir_relocatingcommit) | 970 | 506 | HIGH | xTaskIncrementTick 0.30 | register_events 0.35 | _tx_mutex_put 0.33 | `littlefs:lfs_dir_relocatingcommit` (0.16, 159) |
| `0x120dc` (lfs_dir_orphaningcommit) | 770 | 385 | HIGH | xStreamBufferSend 0.30 | register_events 0.33 | _tx_mutex_put 0.31 | `littlefs:lfs_dir_orphaningcommit` (0.39, 115) |
| `0x12544` | 416 | 225 | - | xQueueSemaphoreTake 0.33 | submit_to_queue_locked 0.30 | _tx_queue_front_send 0.29 | `littlefs:lfs_file_opencfg_` (0.00, 86) |
| `0x125a8` (lfs_dir_drop) | 54 | 29 | HIGH | prvReloadTimer 0.50 | k_work_poll_init 0.48 | - | `littlefs:lfs_dir_drop` (0.45, 20) |
| `0x125e4` (lfs_file_opencfg_) | 556 | 331 | HIGH | xQueueSemaphoreTake 0.30 | z_add_timeout 0.32 | _tx_queue_receive 0.30 | `littlefs:lfs_file_opencfg_` (0.42, 210) |
| `0x12820` (lfs_format) | 182 | 109 | HIGH | xTaskResumeFromISR 0.41 | z_impl_k_msgq_get 0.40 | _tx_timer_initialize 0.39 | `littlefs:lfs_format` (0.35, 66) |
| `0x128e8` (lfs_mount) | 320 | 181 | HIGH | xStreamBufferSend 0.35 | z_impl_k_mutex_lock 0.34 | _tx_mutex_get 0.35 | `littlefs:lfs_mount` (0.26, 89) |
| `0x12a3c` (lfs_remove) | 214 | 111 | HIGH | xQueuePeek 0.42 | k_mbox_put 0.40 | _tx_thread_terminate 0.33 | `littlefs:lfs_remove` (0.41, 45) |
| `0x12b18` (lfs_rename) | 576 | 300 | HIGH | xQueueSemaphoreTake 0.32 | register_events 0.32 | _tx_queue_front_send 0.32 | `littlefs:lfs_rename` (0.24, 107) |
| `0x12d6c` (lfs_mkdir) | 318 | 153 | HIGH | xQueuePeek 0.40 | k_heap_realloc 0.36 | _txe_queue_create 0.33 | `littlefs:lfs_mkdir` (0.33, 47) |
| `0x12eb8` (lfs_dir_open) | 124 | 80 | HIGH | xTaskCreateStatic 0.40 | k_work_cancel_sync 0.38 | _tx_thread_initialize 0.37 | `littlefs:lfs_dir_open` (0.32, 32) |
| `0x12f3c` (lfs_dir_read) | 150 | 98 | HIGH | xQueueReceiveFromISR 0.36 | k_mbox_get 0.38 | _txe_byte_pool_create 0.33 | `littlefs:lfs_dir_read` (0.25, 21) |
| `0x12fdc` (lfs_crc) | 50 | 25 | HIGH | uxTaskGetStackHighWaterMark 0.27 | - | - | `littlefs:lfs_crc` (0.63, 0) |
| `0x13014` | 22 | 15 | - | xEventGroupGetStaticBuffer 0.38 | z_pend_thread 0.47 | _txe_block_pool_prioritize 0.23 | `zephyr:z_pend_thread` (0.03, 2) |
| `0x13058` | 36 | 20 | CAND | xEventGroupGetBitsFromISR 0.55 | z_handle_obj_poll_events 0.63 | _tx_thread_stack_error_handler 0.52 | `zephyr:z_handle_obj_poll_events` (0.08, 0) |
| `0x13080` | 74 | 32 | - | xTimerPendFunctionCallFromISR 0.31 | k_thread_state_str 0.29 | - | `mcux-sdk:SDK_Malloc` (0.02, 0) |
| `0x13920` | 76 | 45 | CAND | prvWriteMessageToBuffer 0.46 | z_impl_device_get_binding 0.58 | _txe_thread_preemption_change 0.46 | `zephyr:z_impl_device_get_binding` (0.10, 0) |
| `0x13974` | 238 | 123 | - | xTaskGenericNotifyWait 0.35 | z_impl_device_init 0.37 | _tx_byte_pool_search 0.33 | `zephyr:z_impl_device_init` (0.02, 0) |
| `0x139a4` | 96 | 62 | - | xTimerGenericCommandFromTask 0.34 | do_device_init 0.50 | _tx_semaphore_put 0.29 | `zephyr:do_device_init` (0.04, 0) |
| `0x13a3c` | 16 | 10 | CAND | xTaskGetTickCountFromISR 0.71 | z_thread_malloc 0.78 | _tx_thread_stack_error_handler 0.67 | `zephyr:z_thread_malloc` (0.04, 0) |
| `0x13a54` | 82 | 52 | - | xStreamBufferResetFromISR 0.36 | cancel_sync_locked 0.41 | _tx_semaphore_create 0.36 | `zephyr:cancel_sync_locked` (0.03, 0) |
| `0x13ad0` | 210 | 97 | - | xQueuePeek 0.37 | k_work_cancel_sync 0.35 | _tx_thread_terminate 0.32 | `littlefs:lfs_format` (0.02, 3) |
| `0x13bec` | 88 | 50 | HIGH | xTimerPendFunctionCall 0.46 | k_mem_slab_alloc 0.93 | _tx_mutex_thread_release 0.45 | `zephyr:k_mem_slab_alloc` (0.36, 6) |
| `0x13c48` | 126 | 70 | HIGH | xTaskCreateStatic 0.41 | z_setup_new_thread 0.53 | _tx_thread_secure_mode_stack_free 0.33 | `zephyr:z_setup_new_thread` (0.12, 15) |
| `0x13ccc` | 84 | 39 | HIGH | xTaskCreateStatic 0.50 | z_impl_k_thread_create 0.86 | _txe_thread_info_get 0.47 | `zephyr:z_impl_k_thread_create` (0.36, 2) |
| `0x13d24` | 188 | 83 | - | vTaskPlaceOnUnorderedEventList 0.38 | z_impl_k_thread_create 0.44 | _txe_event_flags_get 0.35 | `zephyr:z_impl_k_thread_create` (0.06, 2) |
| `0x13dc4` | 172 | 89 | CAND | xStreamBufferReceive 0.45 | put_msg_in_queue 0.58 | _txe_semaphore_create 0.38 | `zephyr:put_msg_in_queue` (0.08, 23) |
| `0x13e74` | 176 | 104 | HIGH | xStreamBufferSendFromISR 0.42 | z_impl_k_msgq_get 0.63 | _txe_semaphore_create 0.40 | `zephyr:z_impl_k_msgq_get` (0.13, 31) |
| `0x13f28` | 236 | 118 | HIGH | xQueueReceive 0.39 | z_impl_k_mutex_lock 0.52 | _txe_mutex_create 0.37 | `zephyr:z_impl_k_mutex_lock` (0.13, 11) |
| `0x1401c` | 114 | 63 | - | xQueueTakeMutexRecursive 0.43 | z_impl_k_mutex_unlock 0.46 | _tx_semaphore_ceiling_put 0.40 | `zephyr:z_impl_k_mutex_unlock` (0.02, 8) |
| `0x14098` | 72 | 33 | CAND | xEventGroupCreateStatic 0.46 | z_impl_k_sem_give 0.56 | _tx_timer_activate 0.42 | `zephyr:z_impl_k_sem_give` (0.06, 1) |
| `0x140e4` | 74 | 32 | HIGH | xQueueGiveMutexRecursive 0.42 | z_impl_k_sem_take 0.87 | _tx_timer_change 0.40 | `zephyr:z_impl_k_sem_take` (0.30, 0) |
| `0x14134` | 174 | 120 | HIGH | vTaskDelete 0.37 | submit_to_queue_locked 0.64 | _tx_byte_pool_search 0.34 | `zephyr:submit_to_queue_locked` (0.27, 29) |
| `0x141f4` | 112 | 55 | HIGH | xQueueGenericCreateStatic 0.43 | k_work_queue_start 0.76 | _txe_thread_secure_stack_allocate 0.44 | `zephyr:k_work_queue_start` (0.24, 11) |
| `0x14264` | 80 | 39 | CAND | prvReloadTimer 0.40 | k_work_schedule_for_queue 0.77 | _txe_semaphore_info_get 0.39 | `zephyr:k_work_schedule_for_queue` (0.21, 1) |
| `0x1432c` | 48 | 35 | - | xTaskGetSchedulerState 0.42 | k_can_yield 0.43 | _txe_thread_delete 0.46 | `threadx:_txe_thread_delete` (0.03, 0) |
| `0x14388` | 60 | 36 | - | xTimerGenericCommandFromTask 0.44 | z_sched_lock_reschedule 0.47 | _tx_mutex_thread_release 0.43 | `zephyr:z_sched_lock_reschedule` (0.03, 4) |
| `0x143d8` | 54 | 35 | HIGH | xQueueGiveMutexRecursive 0.37 | z_sched_lock_reschedule 0.69 | _txe_semaphore_get 0.42 | `zephyr:z_sched_lock_reschedule` (0.12, 10) |
| `0x14414` | 110 | 65 | CAND | xTaskDelayUntil 0.38 | z_sched_yield 0.56 | _tx_mutex_thread_release 0.33 | `zephyr:z_sched_yield` (0.03, 2) |
| `0x14488` | 100 | 61 | - | xTimerGenericCommandFromTask 0.37 | z_sched_yield 0.52 | _tx_event_flags_info_get 0.36 | `zephyr:z_sched_yield` (0.01, 4) |
| `0x144f0` | 42 | 23 | - | xTaskCatchUpTicks 0.43 | z_fatal_error 0.49 | - | `zephyr:z_fatal_error` (0.03, 0) |
| `0x14520` | 44 | 20 | CAND | xQueueCreateMutex 0.52 | z_pend_thread 0.63 | _tx_misra_memset 0.50 | `zephyr:z_pend_thread` (0.09, 2) |
| `0x145b0` | 50 | 23 | - | vTaskPlaceOnEventList 0.49 | z_fatal_error 0.54 | _txe_thread_delete 0.43 | `zephyr:z_fatal_error` (0.04, 0) |
| `0x14678` | 32 | 15 | CAND | eTaskGetState 0.56 | reschedule 0.90 | _tx_thread_identify 0.52 | `zephyr:reschedule` (0.34, 0) |
| `0x1469c` | 56 | 24 | CAND | xStreamBufferNextMessageLengthBytes 0.38 | z_impl_k_thread_resume 0.64 | _tx_timer_activate 0.32 | `zephyr:z_impl_k_thread_resume` (0.09, 0) |
| `0x146d8` | 114 | 50 | - | vEventGroupDelete 0.32 | unready_thread 0.37 | _tx_mutex_thread_release 0.28 | `zephyr:unready_thread` (0.01, 7) |
| `0x1473c` | 36 | 18 | - | vRestoreContextOfFirstTask 0.26 | z_reschedule_irqlock 0.48 | _tx_thread_identify 0.46 | `zephyr:z_reschedule_irqlock` (0.00, 0) |
| `0x147ac` | 120 | 67 | CAND | xTaskDelayUntil 0.39 | z_sched_yield 0.60 | _tx_mutex_thread_release 0.37 | `zephyr:z_sched_yield` (0.05, 2) |
| `0x14828` | 124 | 62 | - | xTaskGenericNotifyStateClear 0.40 | z_impl_k_condvar_wait 0.38 | _tx_semaphore_create 0.32 | `freertos-kernel:xTaskGenericNotifyStateClear` (0.01, 0) |
| `0x148b0` | 44 | 24 | - | vStreamBufferDelete 0.47 | z_impl_k_thread_suspend 0.48 | _txe_thread_delete 0.38 | `zephyr:z_impl_k_thread_suspend` (0.01, 0) |
| `0x149b4` | 30 | 16 | CAND | xEventGroupClearBits 0.65 | k_heap_aligned_alloc 0.62 | _tx_event_flags_info_get 0.46 | `freertos-kernel:xEventGroupClearBits` (0.03, 0) |
| `0x149d8` | 28 | 17 | - | uxTaskPriorityGet 0.51 | z_fatal_error 0.45 | - | `freertos-kernel:uxTaskPriorityGet` (0.00, 0) |
| `0x14a0c` | 66 | 33 | - | xTimerGenericCommandFromISR 0.43 | z_timeout_remaining 0.42 | _txe_thread_delete 0.44 | `threadx:_txe_thread_delete` (0.01, 0) |
| `0x14a20` | 58 | 32 | - | xTimerGenericCommandFromTask 0.53 | next_timeout 0.46 | _txe_thread_delete 0.40 | `freertos-kernel:xTimerGenericCommandFromTask` (0.06, 0) |
| `0x14a60` | 50 | 28 | - | xTaskPeriodicDelay 0.45 | notify_queue_locked 0.45 | _tx_semaphore_info_get 0.49 | `threadx:_tx_semaphore_info_get` (0.04, 1) |
| `0x14a98` | 228 | 110 | - | xStreamBufferSendFromISR 0.34 | z_add_timeout 0.48 | _tx_thread_delete 0.35 | `zephyr:z_add_timeout` (0.09, 11) |
| `0x14b84` | 282 | 105 | - | xTaskCheckForTimeOut 0.34 | sys_clock_announce_locked 0.37 | _tx_thread_terminate 0.36 | `zephyr:sys_clock_announce_locked` (0.00, 1) |
| `0x14c58` | 46 | 17 | CAND | xEventGroupSetBitsFromISR 0.48 | sys_clock_tick_get 0.71 | _tx_thread_stack_error_handler 0.43 | `zephyr:sys_clock_tick_get` (0.10, 0) |
| `0x14d70` | 88 | 46 | HIGH | xTaskCreateStatic 0.42 | z_impl_k_timer_start 0.55 | _tx_thread_reset 0.30 | `zephyr:z_impl_k_timer_start` (0.12, 12) |
| `0x14dcc` | 170 | 72 | HIGH | xTaskCreate 0.41 | z_impl_k_poll 0.84 | - | `zephyr:z_impl_k_poll` (0.43, 22) |
| `0x14f24` | 30 | 15 | CAND | xTaskCatchUpTicks 0.62 | k_heap_aligned_alloc 0.56 | _tx_thread_stack_error_handler 0.56 | `littlefs:lfs_file_open` (0.01, 0) |
| `0x14f54` | 58 | 39 | - | xTimerGenericCommandFromTask 0.48 | z_timeout_remaining 0.44 | _txe_thread_reset 0.44 | `freertos-kernel:xTimerGenericCommandFromTask` (0.01, 0) |
| `0x14f94` | 82 | 44 | - | xQueuePeekFromISR 0.48 | k_work_poll_init 0.48 | _txe_thread_info_get 0.41 | `mcux-sdk:FLASHIAP_CopyRamToFlash` (0.00, 0) |
| `0x14fec` | 74 | 40 | - | xQueuePeekFromISR 0.51 | z_work_submit_to_queue 0.48 | _txe_block_pool_info_get 0.43 | `freertos-kernel:xQueuePeekFromISR` (0.03, 0) |
| `0x1503c` | 58 | 29 | CAND | xQueuePeekFromISR 0.57 | z_work_submit_to_queue 0.55 | _txe_block_pool_info_get 0.44 | `freertos-kernel:xQueuePeekFromISR` (0.03, 0) |
| `0x1507c` | 194 | 128 | - | xQueueGenericSendFromISR 0.33 | signal_poll_event 0.32 | _txe_mutex_create 0.30 | `mcux-sdk:I2C_MasterTransferBlocking` (0.00, 10) |
| `0x15144` | 1096 | 561 | - | prvTimerTask 0.25 | register_events 0.31 | _tx_mutex_put 0.27 | `zephyr:register_events` (0.02, 24) |
| `0x155d0` | 1000 | 561 | - | prvTimerTask 0.26 | register_events 0.32 | _tx_mutex_put 0.27 | `littlefs:lfs_rename` (0.01, 18) |
| `0x159bc` | 408 | 217 | - | xStreamBufferSend 0.29 | z_impl_k_pipe_write 0.29 | _txe_thread_create 0.26 | `mcux-sdk:I2C_MasterTransferBlocking` (0.00, 4) |
| `0x15b4c` | 68 | 43 | - | xTimerGenericCommandFromISR 0.39 | z_queue_node_peek 0.39 | _txe_thread_preemption_change 0.41 | `threadx:_txe_thread_preemption_change` (0.02, 0) |
| `0x15bde` | 52 | 26 | - | xQueueCreateCountingSemaphoreStatic 0.53 | z_handle_obj_poll_events_all 0.53 | _txe_thread_time_slice_change 0.39 | `zephyr:z_handle_obj_poll_events_all` (0.00, 0) |
| `0x15c12` | 28 | 17 | - | - | z_arm_interrupt_init 0.39 | - | `zephyr:z_arm_interrupt_init` (0.06, 0) |
| `0x15c32` | 24 | 10 | CAND | uxQueueMessagesWaiting 0.74 | k_queue_prepend 0.70 | _tx_misra_memset 0.67 | `mcux-sdk:RESET_PeripheralReset` (0.01, 0) |
| `0x15c5c` | 52 | 24 | - | xQueueCreateMutexStatic 0.41 | k_work_cancel_delayable 0.41 | _txe_block_pool_info_get 0.33 | `freertos-kernel:xQueueCreateMutexStatic` (0.00, 0) |
| `0x15c90` | 98 | 34 | - | xStreamBufferNextMessageLengthBytes 0.26 | z_impl_k_wakeup 0.36 | - | `mcux-sdk:USART_GetDefaultConfig` (0.01, 0) |
| `0x15cf2` | 26 | 13 | CAND | xQueueCreateMutexStatic 0.71 | k_queue_append 0.67 | _tx_misra_memset 0.76 | `threadx:_tx_misra_memset` (0.05, 0) |
| `0x15d0c` | 32 | 13 | CAND | xQueueCreateMutexStatic 0.64 | k_heap_alloc 0.64 | _tx_misra_memset 0.67 | `threadx:_tx_misra_memset` (0.02, 0) |
| `0x15d2c` | 42 | 15 | - | xQueueCreateMutex 0.43 | z_impl_k_event_wait_safe 0.48 | - | `zephyr:z_impl_k_event_wait_safe` (0.00, 0) |
| `0x15d8e` | 44 | 20 | CAND | xQueueCreateMutex 0.58 | z_impl_k_busy_wait 0.48 | _tx_misra_memset 0.43 | `littlefs:lfs_dir_commit` (0.09, 0) |
| `0x15dca` | 26 | 21 | - | prvCopyDataFromQueue 0.41 | z_impl_k_queue_peek_head 0.38 | _tx_misra_thread_stack_check 0.41 | `mcux-sdk:POWER_CycleCpuAndFlash` (0.01, 0) |
| `0x15de4` | 42 | 30 | - | prvCopyDataFromQueue 0.39 | event_walk_op 0.38 | _tx_initialize_kernel_setup 0.42 | `threadx:_tx_initialize_kernel_setup` (0.00, 0) |
| `0x15e0e` | 86 | 42 | - | xQueueGiveMutexRecursive 0.39 | z_impl_k_timer_start 0.36 | _txe_event_flags_info_get 0.28 | `freertos-kernel:xQueueGiveMutexRecursive` (0.02, 0) |
| `0x15e2c` | 88 | 46 | - | prvReadMessageFromBuffer 0.49 | k_work_cancel_delayable_sync 0.48 | _tx_mutex_thread_release 0.36 | `freertos-kernel:prvReadMessageFromBuffer` (0.01, 0) |
| `0x15ea8` | 148 | 72 | - | xEventGroupWaitBits 0.41 | do_device_init 0.35 | _tx_thread_terminate 0.32 | `freertos-kernel:xEventGroupWaitBits` (0.00, 0) |
| `0x15f56` | 170 | 85 | - | xStreamBufferResetFromISR 0.39 | z_impl_k_queue_get 0.36 | _tx_thread_initialize 0.37 | `littlefs:lfs_bd_flush` (0.00, 0) |
