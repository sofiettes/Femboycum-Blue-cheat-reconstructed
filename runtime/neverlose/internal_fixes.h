#ifndef NEVERLOSE_INTERNAL_FIXES_H
#define NEVERLOSE_INTERNAL_FIXES_H

void fix_mem_dispatcher();
void fix_sha256();
void hijack_requestor();
void install_crypto_capture();
void apply_client_patches(void* cl);
void apply_missing_entity_fix();

#endif // NEVERLOSE_INTERNAL_FIXES_H
