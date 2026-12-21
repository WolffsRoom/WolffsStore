#ifndef WS_BG_MESSAGES_H
#define WS_BG_MESSAGES_H
#include <stdint.h>
#include "loader_guard.h"
static inline const char *ws_bg_error_text(int code,int pt,int fileonly){
 switch((uint32_t)code){
 case (uint32_t)-10005:return pt?"A pausa só está disponível durante a transferência.":"Pause is only available during transfer.";
 case (uint32_t)-10006:return pt?"Aguarde a confirmação do serviço.":"Wait for the service to acknowledge.";

 case 0x80024302u: case 0x80024303u: case 0x8001000cu:
  return pt?"Memória insuficiente. Reinicie o Vita.":"Not enough memory. Restart your Vita.";
 case (uint32_t)-10004:
  return pt?"Outro serviço LiveArea ativo. Reinicie o Vita.":"Another LiveArea service is active. Restart your Vita.";
 case 0x8002d000u:
  return pt?"Falha ao iniciar LiveArea. Reinicie o Vita.":"LiveArea startup failed. Restart your Vita.";
 case (uint32_t)WS_LOAD_RESTART: case (uint32_t)WS_LOAD_UNCERTAIN:
  return pt?"Reinicie o Vita para atualizar a LiveArea.":"Restart your Vita to update LiveArea.";
 case 0x80010011u:
  return fileonly?(pt?"O ZIP já existe em Downloads.":"ZIP already exists in Downloads."):(pt?"Dados já existem. Use Na Loja.":"Data already exists. Use In Store.");
 case 0x8001001cu:return pt?"Espaço insuficiente no cartão.":"Not enough storage space.";
 case 0x8001004au:return pt?"SHA-256 divergente. Arquivo rejeitado.":"SHA-256 mismatch. File rejected.";
 case (uint32_t)-401: case (uint32_t)-403:return pt?"R2: acesso de teste indisponível.":"R2: test access unavailable.";
 case (uint32_t)-404:return pt?"Arquivo indisponível no servidor.":"File unavailable on the server.";
 case (uint32_t)-5:return pt?"Rede indisponível após retomadas.":"Network unavailable after retries.";
 default:return (const char*)0;
 }
}
#endif
