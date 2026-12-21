# Atualização: residente independente (v1.3.9 Beta Test)

Esta seção substitui as referências de arquitetura, build e fila antigas abaixo, que permanecem como histórico.

- Módulo: module/wolffs-download-service.suprx, compilado pelo CMake da Store em resident/, sem checkout externo.
- Fila: ux0:data/WolffsStoreService/queue-v1/. Diagnóstico: ux0:data/WolffsStoreService/service.log e service.prev.log. Somente códigos numéricos, sem credenciais.
- RE4 R2: modo download-only, ZIP de 2511645092 bytes, SHA-256 fixo, destino ux0:Downloads/re4gc-r2-test.zip, sem sobrescrever. Autorização de teste existente, não distribuível em produção.
- Updater externo e assets conferidos byte a byte contra 1.3.7, excluindo SFO versionado.
- Build: cmake -S . -B build-beta-test -DCMAKE_BUILD_TYPE=Release -DWS_BACKGROUND_DATA=ON -DWS_BACKGROUND_TEST=ON -DWS_R2_TEST=ON -DWS_BETA_TEST=ON; cmake --build build-beta-test -j8.
- Artefato: artifacts/beta-test/WolffsStore-v1.3.9-BetaTest.vpk, 7828684 bytes, SHA-256 f2f18e668ec06a293ba978daca238a4f0fdb9285b3d72f07be4dbccf1be99639. FTP verificado.
- Teste físico 1.3.7: ZIP público 8 MiB concluído e hash confirmado. Teste físico 1.3.9, R2, notificações, coexistência e autorização definitiva de produção continuam pendentes. Não publicar o VPK beta como atualização oficial.
- Para repetir o ZIP sintético, mover a pasta ux0:data/WolffsStoreLiveAreaCheck136/ anterior, sem remover os dados de jogos. Reiniciar o Vita e iniciar Store antes do FileManager.

---

# Wolff's Store — Downloads em segundo plano na LiveArea

**Atualizado:** 13/12/2026
**Base:** Wolff's Store v1.2.0 / LiveAreaPlus Data Service v1
**Escopo:** arquitetura, uso, compilação, persistência, segurança, diagnóstico e integração R2.

## 1. Estado atual

A Store possui dois caminhos de download: o cliente interno, que permanece em execução dentro do aplicativo, e um serviço residente compartilhado com o FileManager, carregado no processo SceShell. Este último permite fechar a Store durante uma transferência de dados compatível.

| Capacidade | Estado verificável |
|---|---|
| Download de ZIP de dados por HTTPS direto na LiveArea | Implementado na build optativa |
| Progresso, cancelamento e recuperação da fila | Implementados |
| Extração e ativação de pasta nova em ux0:data | Implementadas |
| SHA-256 e retomada HTTP Range | Implementados, com condições descritas abaixo |
| Download R2 autenticado dentro da Store | Implementado; usuário relatou funcionamento no Vita |
| Download R2 autenticado no residente | Não presente no código local inspecionado |
| R2 como primeira opção geral | Requisito aprovado; não comprovado na implementação atual |
| Downloads beta privados e reports | Evolução planejada; fora da implementação atual |

O usuário declarou a Etapa 1 concluída no planejamento do programa Beta Testers. Isso não substitui a comprovação técnica das funções: o código disponível ainda exclui o arquivo R2 de teste da fila de dados em segundo plano. Se houver uma build posterior, comparar seu código, hash e logs antes de atualizar este estado.

## 2. Uso no PS Vita

1. Instalar a build de teste, que utiliza o Title ID WFFS90042 e não substitui a Store oficial WFFS00042.
2. Reiniciar o Vita. Abrir a Store de teste antes do FileManager, para evitar que uma versão incompatível do residente já esteja carregada.
3. Em Settings, manter habilitada a opção de downloads em segundo plano.
4. Abrir um post com um pacote de dados ZIP elegível e escolher **Na Loja** ou **Em segundo plano**.
5. Aguardar a confirmação de envio à LiveArea na tela Downloads antes de fechar a Store.
6. Acompanhar o progresso pelas notificações da LiveArea. Manter Wi-Fi disponível.
7. Após extração, retornar à LiveArea ou fechar o aplicativo em primeiro plano quando necessário para concluir a ativação dos dados.
8. Reabrir a Store para consultar o resultado ou cancelar uma tarefa pendente. Após reinício do console, reabrir a Store para recarregar o residente e recuperar a fila.

Não é necessário editar ur0:tai/config.txt nem reativar Download Enabler, FMLiveArea ou VitaHomebrewUpdate. O módulo é empacotado no VPK e carregado via taiHEN. Fechar a Store não equivale a suspender ou desligar o console: não há garantia de transferência durante suspensão.

## 3. Arquitetura

    Store (UI / catálogo / jobs)
      -> filtro ws_bg_supported()
      -> seleção de download em segundo plano
      -> ws_bg_submit()
      -> fila persistente LP_DATA_ROOT
      -> SceShell / shared-data-service.suprx
      -> HTTPS / SHA-256 / ZIP staging / commit
      -> notificações LiveArea + status persistido
      -> recuperação na Store

O aplicativo principal usa libcurl/OpenSSL para os downloads internos. O residente usa uma pilha HTTPS independente, com Mbed TLS e integração com o ambiente ScePaf/SceShell. Alterar apenas net.c não acrescenta autenticação ao residente.

A Store identifica SceShell pelo nome NPXS19999 e carrega o módulo com taiLoadStartModuleForPid. O serviço permanece residente até reiniciar o console. A fila é compartilhada com o FileManager, mas cada pedido tem um owner; a Store só aceita seus próprios estados. A serialização evita executar simultaneamente operações concorrentes de instalação pelo mesmo residente.

### Marcadores de compatibilidade

- ux0:data/LiveAreaPlus/data-service.ready — conteúdo LPDataService1.
- ux0:data/FileManager/bginstall-v9.ready — heartbeat do serviço compartilhado.
- Protocolo anterior do FileManager: FMBackgroundInstaller9-Async2.

A primeira verificação remove marcadores possivelmente obsoletos e aguarda sua recriação. Se um residente incompatível estiver ativo, o cliente falha de forma controlada em vez de tentar carregar uma segunda instância. Reiniciar o Vita é o procedimento indicado para substituição.

## 4. Código e pontos de integração

Raiz da Store atual:

    G:\SDKVita\WolffsStore\workspaces\store-main

| Arquivo | Responsabilidade |
|---|---|
| src/main.c | Settings, opção de download, escolha Na Loja / Em segundo plano |
| src/catalog.h | Tipos Download, campos data_root e data_sha256 |
| src/store.c | Leitura do catálogo e metadados dos downloads |
| src/jobs.c / jobs.h | Fila da Store, submissão, restauração, progresso e cancelamento |
| src/background_data.c / .h | Elegibilidade, carregamento do residente, owner e IPC persistente |
| src/vendor/liveareaplus/data_job.h | Contrato LpDataJob, estados, constantes e caminhos |
| src/vendor/liveareaplus/data_job.c | Validação de pedidos e caminhos |
| src/vendor/liveareaplus/data_queue_io.c | Leitura, escrita e persistência |
| service-overrides/data_worker.cpp | Código de referência local do worker de dados e HTTP Range |
| service-overrides/tls_platform.c | Adaptação TLS para o ambiente residente |
| src/net.c | Cliente interno e download privado R2 experimental |
| src/re4_install.c | Instalação específica RE4/multipartes |
| CMakeLists.txt | Flags de build e empacotamento do helper |

Projeto compartilhado: G:\SDKVita\FileManager. A origem LiveAreaPlus é indicada por FM_LP_SOURCE_DIR na compilação do helper; resolver o checkout correto antes de reconstruir. Os arquivos service-overrides são referências locais e não provam, isoladamente, que uma alteração foi incorporada ao binário do residente.

## 5. Contrato da fila

Diretório:

    ux0:data/LiveAreaPlus/data-queue-v1/<token-hex>/

O token acima é o identificador numérico do job, não uma credencial de autenticação.

| Arquivo | Função |
|---|---|
| request | Pedido persistente |
| status | Último estado publicado pelo residente |
| cancel | Sinal de cancelamento |
| hidden | Histórico dispensado na Store |
| archive.part | ZIP parcial |
| stage | Extração temporária |

LpDataJob possui magic 0x3144504c, versão 1, token, estado, resultado, índice do download, contadores de 64 bits, owner, slug, release, title, URL, root, SHA-256 e filename. O formato binário deve permanecer compatível entre a Store e o residente. Mudanças incompatíveis exigem negociação de capacidade e versão de protocolo.

Estados:

    QUEUED -> DOWNLOAD -> VERIFY -> EXTRACT -> WAIT -> COMMIT -> DONE
    Erro ou cancelamento -> ERROR / CANCELLED

A escrita usa temporário, backup e rename. A limpeza normal de WS_DL não alcança a fila compartilhada. A Store recupera pedidos por owner e reconstitui os jobs quando reaberta. O marcador .liveareaplus-install ajuda a identificar um commit já efetuado se houver interrupção antes de publicar o resultado final. Arquivos grandes temporários são eliminados após persistência do resultado terminal; pedidos e estados pequenos ficam disponíveis para histórico.

## 6. Elegibilidade e segurança do ZIP

O filtro atual aceita:

- DL_DATA, ZIP sem senha, link HTTPS direto (ou espelho direto).
- ZIP com compressão Store ou Deflate.
- Uma única raiz de jogo: MeuJogo/..., data/MeuJogo/... ou ux0/data/MeuJogo/....
- Destino novo em ux0:data; não substituir automaticamente uma pasta existente.

Não aceita na fila atual: DL_FILE, VPKs da Store, RE4 com re4_mode, RAR/7z, traduções protegidas e páginas intermediárias de Mega, MediaFire ou Google Drive. O FileManager tem seu próprio caminho de instalação de VPKs no serviço compartilhado; isso não significa suporte automático a VPK em segundo plano na Store.

A varredura do ZIP deve rejeitar traversal, symlinks, raízes múltiplas, nomes inválidos, arquivos fora da raiz e caminhos protegidos. Diretórios vazios não são materializados. A extração ocorre em staging, com CRC, e a ativação usa rename para uma pasta nova. Não usar PromoterUtil para ZIPs de dados nem criar uma bolha de jogo.

Metadados opcionais no catálogo:

```json
{
  "tipo": "dados",
  "arquivo": "MeuJogo.zip",
  "url": "https://example.com/MeuJogo.zip",
  "pasta_dados": "MeuJogo",
  "sha256": "<64 caracteres hexadecimais minusculos>"
}
```

Sem pasta_dados, a raiz é derivada do ZIP. Sem SHA-256 esperado, TLS e CRC são verificados e o hash recebido é registrado, mas isso não autentica uma versão específica do conteúdo.

## 7. Rede, retomada e desempenho

O worker de referência em service-overrides/data_worker.cpp usa HTTPS, Accept-Encoding: identity, requisições Range e leitura/escrita em blocos de até 256 KiB. O tamanho total vem da resposta HTTP validada; contadores são de 64 bits. O código de referência limita o arquivo a 16 GiB.

Com SHA-256 esperado e total conhecido, o prefixo existente é relido para reconstruir o hash antes da retomada. Validar status 206, Content-Range, tamanho total e início do intervalo; se o servidor devolver 200 ao tentar retomar, reiniciar o arquivo. Sem hash esperado, reiniciar a parte incompleta. O SHA-256 final precisa coincidir antes da extração.

Na implementação de referência, o progresso de download ocupa até 80% do progresso nativo, reservando espaço para verificação, extração e commit. O residente publica estados para a Store e utiliza as notificações nativas. Não prometer taxa fixa: Wi-Fi, CPU, TLS, cartão e atividades do SceShell afetam o desempenho.

## 8. Cloudflare R2: estado e evolução

O Worker privado existente está em:

    G:\SDKVita\WolffsStore\r2-worker

Endpoint de teste: https://downloads.wolffsroom.store/v1/download/re4gc.zip

O bucket não é público. O Worker valida autenticação e permite GET/HEAD, Range e If-Match para o objeto de teste. A credencial de teste foi configurada sem expiração, permanecendo revogável. A Store experimental usa TLS verificado, ETag, retomada durante a sessão e SHA-256 do ZIP.

O arquivo R2 é cadastrado como DL_FILE e salvo em ux0:Downloads/re4gc-r2-test.zip. O teste não altera o jogo instalado. O cliente interno lê uma credencial local; essa solução de teste não atende ao requisito final de impedir que usuários acessem um segredo compartilhado.

### Requisitos da próxima integração (não implementados nesta revisão)

- Priorizar R2 quando o catálogo disponibilizar um objeto R2. Preservar a ordem configurada dos demais mirrors públicos e não usar mirrors públicos para builds privadas.
- Habilitar autenticação no residente, sem inserir segredos administrativos na URL, logs, request/status da fila ou VPK.
- Manter autorização do usuário sem expiração obrigatória até revogação; credenciais de transferência podem ser renovadas automaticamente. Um segredo fixo embutido no executável é extraível.
- Restringir o envio de autorização ao host e caminho R2 autorizados; não encaminhar credenciais em redirects para terceiros. TLS deve falhar fechado.
- Adotar identificadores de objeto e autorização por arquivo/projeto. Não transformar a fila em proxy arbitrário nem confiar em paths/URLs fornecidos pelo cliente.
- Versionar a capacidade do residente se o protocolo precisar mudar. Não reutilizar silenciosamente um helper antigo.
- Diferenciar download-only (ZIP/VPK em Downloads) e instalação de dados. A instalação não deve ser acionada automaticamente para o RE4 de teste.
- Integrar cancelamento, retomada, validação de hash e revogação no fluxo residente.
- Para a futura seção Beta Testers, aplicar autorização no servidor a cada pedido e nunca publicar URLs privadas no catálogo público.

## 9. Builds

| Configuração | Valor |
|---|---|
| Versão base | 1.2.0 |
| Title ID oficial | WFFS00042 |
| Title ID teste | WFFS90042 |
| WS_BACKGROUND_DATA | ON para habilitar residente; OFF por padrão |
| WS_BACKGROUND_TEST | ON para variante isolada |
| WS_BG_HELPER | Caminho para shared-data-service.suprx |
| WS_R2_TEST | ON somente na variante de teste R2 |

Helper disponível localmente:

    build-background-helper/module/shared-data-service.suprx

Build do helper: configurar FileManager com FM_SHARED_DATA_SERVICE=ON e FM_LP_SOURCE_DIR apontando para o checkout LiveAreaPlus correto; gerar bginstaller.suprx-self, conferir a versão e usar o binário resultante na Store.

Exemplo de compilação da Store no container VitaSDK (a partir da raiz montada em /project):

```sh
cmake -S . -B build-r2-livearea-test \
  -DCMAKE_BUILD_TYPE=Release \
  -DWS_BACKGROUND_DATA=ON \
  -DWS_BACKGROUND_TEST=ON \
  -DWS_R2_TEST=ON \
  -DWS_BG_HELPER=/project/build-background-helper/module/shared-data-service.suprx
cmake --build build-r2-livearea-test -j4
```

Artefatos encontrados:

- artifacts/background-test/WolffsStore-BackgroundTest.vpk — 7.706.217 bytes.
- artifacts/r2-livearea-test/WolffsStore-v1.2.0-LiveArea-R2-Test.vpk — 7.818.869 bytes; SHA-256 2f848ed9e6aa3680da2ba1efe6e5907c02586109ce18d984c28228ebd9e37e53.

A variante isolada usa ux0:data/WolffsStoreBgTest e desativa a autoatualização oficial. As duas variantes de teste compartilham WFFS90042 e podem substituir uma à outra; a loja oficial permanece separada. O VPK R2 inclui o helper e o bundle CA, mas não uma credencial administrativa.

## 10. Diagnóstico e validação

Logs relevantes:

    ux0:data/WolffsStoreBgTest/logs/wolffsstore.log
    ux0:data/WolffsStore/logs/wolffsstore.log
    ux0:data/FileManager/bginstall.log
    ux0:data/LiveAreaPlus/data-queue-v1/<job>/status

Coleta FTP anterior:

    G:\SDKVita\WolffsStore\logs\r2-vita-20261213-122051

O log da Store beta registrou uma tentativa às 12:11:44 de 13/12/2026, cancelada às 12:11:59. Isso não prova falha de rede ou crash nem conclusão do ZIP. O usuário relatou download R2 interno funcional, porém sem segundo plano.

A documentação anterior registra testes host de traversal, ZIP inválido, CRC, persistência, IO curto, colisão de token, rollback, cancelamento, retomada, hash divergente, recuperação após commit e regressões de VPK. Esses resultados foram documentados anteriormente; não foram reexecutados nesta atualização documental.

Checklist físico de aceitação:

- [ ] Instalar a beta correta após reiniciar o Vita.
- [ ] Baixar ZIP público elegível, confirmar notificação e fechar completamente a Store.
- [ ] Conferir progresso e conclusão, pasta correta e integridade.
- [ ] Reabrir a Store e recuperar a fila/histórico.
- [ ] Testar cancelamento, Wi-Fi interrompido, retomada com hash e reinício sem hash.
- [ ] Testar pasta de destino existente, ZIP inválido e espaço insuficiente.
- [ ] Verificar convivência com FileManager e aplicativos em primeiro plano.
- [ ] Após implementar R2 no residente, repetir os testes com arquivo privado, HTTP 403, revogação, Range e SHA-256.
- [ ] Confirmar R2 prioritário e fallback apenas quando permitido pelo catálogo.
- [ ] Verificar que logs, status, URLs e VPK não expõem credenciais administrativas.

## 11. Próximos passos

1. Confirmar se há uma build mais recente da Etapa 1 e recuperar seu código e logs.
2. Integrar autenticação R2 ao residente com protocolo de capacidade compatível.
3. Adicionar modo download-only e preservar o instalador RE4 específico.
4. Implementar seleção de R2 por objeto do catálogo e fallback controlado.
5. Compilar helper e Store a partir da mesma revisão, validar no console e registrar hashes.
6. Integrar programa Beta Testers sobre a infraestrutura validada.

## 12. Licenças e histórico

Preservar avisos GPL-3.0-or-later do FileManager/LiveAreaPlus e licenças dos componentes Mbed TLS/miniz. Este documento complementa docs/download-dados-segundo-plano.md, que foi preservado como registro da implementação inicial de 12/12/2026.

Esta revisão foi produzida a partir do código e artefatos disponíveis no PCWolff. Nenhuma alteração de firmware, credenciais, servidor, código executável ou VPK foi realizada durante a atualização documental.
