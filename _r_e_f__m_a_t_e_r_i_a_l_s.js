var _r_e_f__m_a_t_e_r_i_a_l_s =
[
    [ "Using Registers Directly", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html", [
      [ "Overview", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#IODEFINE_OVERVIEW-overview", null ],
      [ "What's in an \"iodefine\"?", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#IODEFINE_OVERVIEW-iodefine-contents", null ],
      [ "Where are iodefine files located?", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#IODEFINE_OVERVIEW-iodefine-location", null ],
      [ "Using the register definitions", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#IODEFINE_OVERVIEW-iodefine-use", [
        [ "Basic register access", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#autotoc_md68", null ],
        [ "Bitfield macros", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#autotoc_md69", null ],
        [ "Arrays and clusters", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#autotoc_md70", null ]
      ] ],
      [ "Tips for writing hardware drivers", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#IODEFINE_OVERVIEW-driver-tips", [
        [ "Channel register access", "_i_o_d_e_f_i_n_e__o_v_e_r_v_i_e_w.html#autotoc_md71", null ]
      ] ]
    ] ],
    [ "FSP v4.0.0 FreeRTOS Stack Migration Guide", "_f_r_e_e_r_t_o_s__m_i_g_r_a_t_i_o_n.html", [
      [ "Overview", "_f_r_e_e_r_t_o_s__m_i_g_r_a_t_i_o_n.html#FREERTOS_MIGRATION-overview", null ],
      [ "Stack Migration Steps", "_f_r_e_e_r_t_o_s__m_i_g_r_a_t_i_o_n.html#FREERTOS_MIGRATION-migration-steps", null ],
      [ "List of Code Change Highlights", "_f_r_e_e_r_t_o_s__m_i_g_r_a_t_i_o_n.html#FREERTOS_MIGRATION-code-changes", null ]
    ] ],
    [ "Cortex-M85 Caches", "_c_m85__c_a_c_h_e_s.html", [
      [ "Changes", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-changes", null ],
      [ "Overview", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-overview", null ],
      [ "CM85 Cache Features", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-cm85-cache-features", null ],
      [ "RA8 Cache Background Information", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-ra8-cache-background-information", [
        [ "CM85 Caches", "_c_m85__c_a_c_h_e_s.html#autotoc_md1", null ],
        [ "Renesas FCACHE", "_c_m85__c_a_c_h_e_s.html#autotoc_md2", null ]
      ] ],
      [ "Cache Maintenance", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-cache-maintenance", null ],
      [ "Typical Cache Maintenance Scenarios", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-typical-cache-maintenance-scenarios", [
        [ "I-Cache, FCACHE Enabled (Default Configuration)", "_c_m85__c_a_c_h_e_s.html#autotoc_md3", [
          [ "Instructions Change", "_c_m85__c_a_c_h_e_s.html#autotoc_md4", null ],
          [ "Data Change", "_c_m85__c_a_c_h_e_s.html#autotoc_md5", null ],
          [ "Instructions and Data Change", "_c_m85__c_a_c_h_e_s.html#autotoc_md6", null ]
        ] ],
        [ "D-Cache, I-Cache, FCACHE Enabled", "_c_m85__c_a_c_h_e_s.html#autotoc_md7", [
          [ "Data Change", "_c_m85__c_a_c_h_e_s.html#autotoc_md8", null ],
          [ "Instructions Change or Instructions and Data Change", "_c_m85__c_a_c_h_e_s.html#autotoc_md9", null ]
        ] ]
      ] ],
      [ "Cache Functions and Macros", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-cache-functions-and-macros", [
        [ "Renesas BSP Configuration Macros", "_c_m85__c_a_c_h_e_s.html#autotoc_md10", null ],
        [ "CMSIS 6 I-Cache Functions", "_c_m85__c_a_c_h_e_s.html#autotoc_md11", null ],
        [ "CMSIS 6 D-Cache Functions", "_c_m85__c_a_c_h_e_s.html#autotoc_md12", null ]
      ] ],
      [ "Cache Details", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-cache-details", [
        [ "I-Cache Details", "_c_m85__c_a_c_h_e_s.html#autotoc_md13", [
          [ "FSP I-Cache and FCACHE Behavior", "_c_m85__c_a_c_h_e_s.html#autotoc_md14", null ],
          [ "User Required I-Cache Maintenance", "_c_m85__c_a_c_h_e_s.html#autotoc_md15", null ]
        ] ],
        [ "D-Cache Details", "_c_m85__c_a_c_h_e_s.html#autotoc_md16", [
          [ "FSP D-Cache Behavior", "_c_m85__c_a_c_h_e_s.html#autotoc_md17", null ],
          [ "User Required D-Cache Maintenance", "_c_m85__c_a_c_h_e_s.html#autotoc_md18", null ],
          [ "Affected Bus Masters", "_c_m85__c_a_c_h_e_s.html#autotoc_md19", null ],
          [ "Other Interactions that are not Bus Masters", "_c_m85__c_a_c_h_e_s.html#autotoc_md20", null ],
          [ "FSP Predefined No-Cache Sections", "_c_m85__c_a_c_h_e_s.html#autotoc_md21", null ]
        ] ]
      ] ],
      [ "Other Information", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-other-information", [
        [ "Cache Maintenance when MPU Configuration Changes", "_c_m85__c_a_c_h_e_s.html#autotoc_md22", null ],
        [ "Cache Maintenance when SAU Configuration Changes", "_c_m85__c_a_c_h_e_s.html#autotoc_md23", null ],
        [ "Memory Attributes and TrustZone", "_c_m85__c_a_c_h_e_s.html#autotoc_md24", null ],
        [ "Cache Maintenance and TrustZone", "_c_m85__c_a_c_h_e_s.html#autotoc_md25", null ],
        [ "The System Address Map and the MPU", "_c_m85__c_a_c_h_e_s.html#autotoc_md26", null ],
        [ "Speculative Instruction Fetching and Data Reads", "_c_m85__c_a_c_h_e_s.html#autotoc_md27", null ],
        [ "Cache Eviction", "_c_m85__c_a_c_h_e_s.html#autotoc_md28", null ],
        [ "Example of D-Cache Eviction and Speculative Read Dangers", "_c_m85__c_a_c_h_e_s.html#autotoc_md29", null ],
        [ "Cache ECC with FSP", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-other-information-cache-ecc-with-fsp", null ],
        [ "MPU Cacheability Attributes", "_c_m85__c_a_c_h_e_s.html#autotoc_md30", null ],
        [ "Cache Behavior with CCR and MSCR", "_c_m85__c_a_c_h_e_s.html#autotoc_md31", null ],
        [ "Cache Errata", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-other-information-cache-errata", null ]
      ] ],
      [ "References", "_c_m85__c_a_c_h_e_s.html#CM85_CACHES-references", [
        [ "Renesas", "_c_m85__c_a_c_h_e_s.html#autotoc_md32", [
          [ "RA8D1", "_c_m85__c_a_c_h_e_s.html#autotoc_md33", null ],
          [ "RA8M1", "_c_m85__c_a_c_h_e_s.html#autotoc_md34", null ],
          [ "RA8T1", "_c_m85__c_a_c_h_e_s.html#autotoc_md35", null ],
          [ "BSP Usage Notes", "_c_m85__c_a_c_h_e_s.html#autotoc_md36", null ]
        ] ],
        [ "Arm", "_c_m85__c_a_c_h_e_s.html#autotoc_md37", [
          [ "Armv8-M and Armv8.1-M Architectures", "_c_m85__c_a_c_h_e_s.html#autotoc_md38", null ],
          [ "Cortex-M85", "_c_m85__c_a_c_h_e_s.html#autotoc_md39", null ],
          [ "CMSIS 6", "_c_m85__c_a_c_h_e_s.html#autotoc_md40", null ]
        ] ]
      ] ]
    ] ],
    [ "Using Ocrypto", "_u_s_i_n_g__o_c_r_y_p_t_o.html", "_u_s_i_n_g__o_c_r_y_p_t_o" ],
    [ "Linker Script Generation Guide", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html", [
      [ "FSP Linker Scripts", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section", [
        [ "Why we changed", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-why", [
          [ "What the new system delivers", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md43", null ]
        ] ],
        [ "What changed (layout &amp; file model)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md45", null ],
        [ "New section model (high level)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-model", null ],
        [ "Interacting with the new flow", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-flow", [
          [ "A) Place objects or code without source edits (recommended)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-mapping", null ],
          [ "B) Source‑level placement (still supported)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md48", null ],
          [ "C) Solution‑level partitioning", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md49", null ]
        ] ],
        [ "Migration guide (step‑by‑step)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-migration", null ],
        [ "Legacy (gcc, llvm) → New <b>output</b> section translation", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-translation", null ],
        [ "Behavior differences worth noting", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-behavior-differences", null ],
        [ "Examples", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-examples", [
          [ "A) Place a DMA buffer in non‑cached RAM (no source edits)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md54", null ],
          [ "B) Run a hot ISR from ITCM (copied from FLASH)", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md55", null ],
          [ "C) Put firmware asset in OSPI1 CS1 ReadOnly", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md56", null ]
        ] ]
      ] ],
      [ "FAQ", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-faq", null ],
      [ "Summary", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-summary", null ],
      [ "Appendix: Linker Input Sections", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-appendix", [
        [ "RAM Target Capability Matrix", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md60", null ],
        [ "ROM Target Capability Matrix", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md61", null ],
        [ "Memory Class Dictionaries", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-appendix-memory-class", null ],
        [ "RAM-Resident Sections", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_sectio-appendix-memory-class-ram", [
          [ "Zero-Initialized RAM", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md62", null ],
          [ "Uninitialized RAM", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md63", null ],
          [ "RAM Initialized from ROM", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md64", null ]
        ] ],
        [ "ROM-Resident Sections", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-appendix-memory-class-rom", [
          [ "Standard ROM Sections", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md65", null ],
          [ "Flash Gap Sections", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#autotoc_md66", null ]
        ] ],
        [ "Summary", "_l_i_n_k_e_r__s_e_c_t_i_o_n.html#linker_section-appendix-memory-class-summary", null ]
      ] ]
    ] ],
    [ "e2 Studio 2026-04 Pin Configuration Workarounds", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html", [
      [ "Changes", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#E2_STUDIO_PIN_CONFIGURATION_WORKAROUNDS-changes", null ],
      [ "Overview", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#E2_STUDIO_PIN_CONFIGURATION_WORKAROUNDS-overview", null ],
      [ "Affected Project Types", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#E2_STUDIO_PIN_CONFIGURATION_WORKAROUNDS-affected-project-types", null ],
      [ "Known Issues", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#E2_STUDIO_PIN_CONFIGURATION_WORKAROUNDS-known-issues", null ],
      [ "Workarounds for Affected Project Types", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#E2_STUDIO_PIN_CONFIGURATION_WORKAROUNDS-workarounds-for-affected-project-types", [
        [ "Workaround For Known Issue 1", "_e2__s_t_u_d_i_o__p_i_n__c_o_n_f_i_g_u_r_a_t_i_o_n__w_o_r_k_a_r_o_u_n_d_s.html#autotoc_md41", null ]
      ] ]
    ] ],
    [ "Backward Compatibility Change for Ethernet on Dual-Core RA8 MCUs", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html", [
      [ "Changes", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-changes", null ],
      [ "Overview", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-overview", null ],
      [ "Applications that may require changes", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-applicable-application", null ],
      [ "Example: Descriptor migration", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-example", null ],
      [ "Migrating applications that use <span class=\"tt\">r_rmac</span> directly", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-migration-rmac", null ],
      [ "Migrating applications that use <span class=\"tt\">r_layer3_switch</span> directly", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-migration-layer3-switch", null ],
      [ "Applications using TrustZone", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-trustzone", null ],
      [ "Migration checklist", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-checklist", null ],
      [ "Applications using higher-level network stacks", "_b_a_c_k_w_a_r_d__c_o_m_p_a_t_i_b_i_l_i_t_y__e_t_h_e_r_n_e_t.html#BACKWARD_COMPATIBILITY_ETHERNET-high-level", null ]
    ] ]
];