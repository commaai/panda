#!/usr/bin/env bash
set -e

DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && pwd )"
PANDA_DIR=$(realpath $DIR/../../)
OPENDBC_ROOT=${OPENDBC_ROOT:-$(python3 -c "import opendbc; print(opendbc.INCLUDE_PATH)")}

GREEN="\e[1;32m"
RED="\e[1;31m"
NC='\033[0m'

cd $PANDA_DIR
if [ -z "${SKIP_BUILD}" ]; then
  scons
fi

FAILED=0
misra() {
  # misrable comes from PATH: no release checks C:2025 yet, so it has to be built from source
  # exits with 1 on findings and 2 on analysis or usage errors
  # opendbc's safety code is checked by opendbc's own MISRA test
  # CMSIS picks its compiler support by __GNUC__, and scons generates the version defines
  # --inline-suppr honors the cppcheck-suppress comments in the sources, misrable reads cppcheck's syntax
  if ! misrable -I $PANDA_DIR -isystem $OPENDBC_ROOT -isystem $PANDA_DIR/board/stm32h7/inc \
         -D__GNUC__=9 -DGITVERSION='"misra"' -DHEALTH_PACKET_VERSION=0x1U -DCAN_PACKET_VERSION_HASH=0x1U \
         --inline-suppr \
         --suppressions-list $DIR/suppressions.txt \
         --external-api $DIR/external_api_vectors.txt \
         --external-leaf $DIR/external_leaf.txt \
         "$@"; then
    printf "${RED}** FAILED: MISRA violations or analysis errors!${NC}\n"
    FAILED=1
  fi
}

printf "\n${GREEN}** PANDA H7 CODE **${NC}\n"
misra -DSTM32H7 -DSTM32H725xx --external-api $DIR/external_api.txt --external-api $DIR/external_api_panda.txt --external-leaf $DIR/external_leaf_panda.txt $PANDA_DIR/board/main.c
printf "\n${GREEN}** PANDA H7 CODE with ALLOW_DEBUG **${NC}\n"
misra -DSTM32H7 -DSTM32H725xx -DALLOW_DEBUG --external-api $DIR/external_api.txt --external-api $DIR/external_api_panda.txt --external-leaf $DIR/external_leaf_panda.txt $PANDA_DIR/board/main.c

# the other builds use a part of the headers they share with board/main.c
SHARED="--suppressions-list $DIR/suppressions_builds.txt"
BOOTSTUB="$PANDA_DIR/board/bootstub.c $PANDA_DIR/board/crypto/rsa.c $PANDA_DIR/board/crypto/sha.c"
# scons builds all of them with ALLOW_DEBUG, except for a release
for DEBUG in "" "-DALLOW_DEBUG"; do
  printf "\n${GREEN}** BODY H7 CODE ${DEBUG:+with ALLOW_DEBUG }**${NC}\n"
  misra -DSTM32H7 -DSTM32H725xx -DPANDA_BODY $DEBUG $SHARED --suppressions-list $DIR/suppressions_generated.txt \
        --external-api $DIR/external_api_body.txt $PANDA_DIR/board/body/main.c
  printf "\n${GREEN}** PANDA H7 BOOTSTUB ${DEBUG:+with ALLOW_DEBUG }**${NC}\n"
  misra -DSTM32H7 -DSTM32H725xx -DBOOTSTUB $DEBUG $SHARED --external-api $DIR/external_api_bootstub.txt --external-api $DIR/external_api_panda.txt $BOOTSTUB
  printf "\n${GREEN}** BODY H7 BOOTSTUB ${DEBUG:+with ALLOW_DEBUG }**${NC}\n"
  misra -DSTM32H7 -DSTM32H725xx -DBOOTSTUB -DPANDA_BODY $DEBUG $SHARED --suppressions-list $DIR/suppressions_body_bootstub.txt \
        --external-api $DIR/external_api_bootstub.txt $BOOTSTUB
done

if [ "$FAILED" -ne 0 ]; then
  exit 1
fi

printf "\n${GREEN}Success!${NC} took $SECONDS seconds\n"
