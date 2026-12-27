/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_INSTALL_H
#define ML_INSTALL_H
#include "fwsc.h"
#ifdef ML_STANDARD_INSTALL
#include "standard.h"
#endif
#define ML_CAPACITY 0x100000u
#define ML_SECTOR 4096u
#define ML_PAGE 256u
#define ML_PROBE_ADDR 0xd6000u
#define ML_SECTORS (ML_CAPACITY/ML_SECTOR)
typedef int (*ml_package_sector)(void *ctx,uint32_t addr,uint8_t *out);
typedef int (*ml_erase_sector)(void *ctx,uint32_t addr);
typedef int (*ml_program_page)(void *ctx,uint32_t addr,const uint8_t *data);
typedef void (*ml_progress)(void *ctx,uint32_t addr);
typedef struct {
    void *ctx;
    ml_package_sector source;
    fwsc_read_at backup,flash;
    ml_erase_sector erase;
    ml_program_page program;
    ml_progress progress;
} ml_install_io;
typedef enum {
    ML_INSTALL_OK,ML_INSTALL_SOURCE,ML_INSTALL_BACKUP,ML_INSTALL_FLASH,
    ML_INSTALL_BACKUP_MISMATCH,ML_INSTALL_CHANGED_SOURCE,ML_INSTALL_ERASE,
    ML_INSTALL_PROGRAM,ML_INSTALL_READBACK,ML_INSTALL_STATE
} ml_install_rc;
typedef struct {
    uint8_t digest[ML_SECTORS][32],original_digest[ML_SECTORS][32],staged[ML_SECTOR],readback[ML_SECTOR];
    uint32_t changed,matching,reset_nonblank,app_written,reset_written,verified,at;
    uint8_t prepared,started,executed;
#ifdef ML_STANDARD_INSTALL
    uint8_t allowed[ML_STD_MASK_BYTES];
#endif
} ml_install;
int ml_install_app(uint32_t addr);
int ml_install_reset(uint32_t addr);
#ifdef ML_STANDARD_INSTALL
ml_install_rc ml_install_prepare_standard(const ml_install_io *io,ml_install *s,const ml_standard_plan *p);
#else
ml_install_rc ml_install_prepare(const ml_install_io *io,ml_install *s);
#endif
ml_install_rc ml_install_execute(const ml_install_io *io,ml_install *s);
ml_install_rc ml_install_verify(const ml_install_io *io,ml_install *s);
/* P4c only: write exactly one known non-application reset sector, restore
 * original bytes, then verify full flash against preflight backup. */
ml_install_rc ml_probe_restore(const ml_install_io *io,ml_install *s);
const char *ml_install_error(ml_install_rc rc);
#endif
