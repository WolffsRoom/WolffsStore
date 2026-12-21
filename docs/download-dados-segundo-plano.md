# ZIPs de dados em segundo plano — teste local

Implementação optativa de 12/12/2026. Não houve publicação, criação de tag ou alteração da loja instalada.

## Uso

1. Instalar `WolffsStore-BackgroundTest.vpk`. Ele cria **Wolff's Store - Dados Beta** (`WFFS90042`), ao lado da loja normal.
2. Reiniciar o Vita e abrir primeiro a Store de teste. Não iniciar o File Manager antes do primeiro download deste teste: um serviço antigo já residente exige reinício para ser substituído com segurança.
3. Num pacote de dados ZIP compatível, escolher **Baixar em segundo plano**. O botão de download atual continua disponível.
4. Aguardar a confirmação de envio na tela Downloads. A Store pode ser fechada; acompanhar a tarefa nas notificações da LiveArea.
5. Ao terminar a extração, voltar à LiveArea/fechar o aplicativo em primeiro plano para ativar os dados. A pasta de destino não é modificada durante download/extração.
6. Reabrir a Store de teste para consultar o resultado ou cancelar pela tela Downloads. Após reinício, reabrir esta Store também recarrega o serviço e recupera a fila.

Não é necessário editar `ur0:tai/config.txt` ou reativar Download Enabler/FMLiveArea/VitaHomebrewUpdate. O VPK inclui o residente compartilhado FM/LiveAreaPlus e o carrega no SceShell ao usar a opção. Sua residência dura até reiniciar o console; a fila permanece no cartão.

## Limites desta primeira etapa

- Somente `DL_DATA`, ZIP sem senha, compressão Store/Deflate, com link HTTPS direto (ou espelho direto).
- O ZIP deve conter uma pasta única de jogo: `MeuJogo/...`, `data/MeuJogo/...` ou `ux0/data/MeuJogo/...`.
- Apenas **pasta de destino nova**. Se `ux0:data/MeuJogo` existir, o serviço recusa sem sobrescrever/remover os dados e orienta usar o download normal.
- RE4/multipartes, traduções protegidas, RAR/7z e páginas de hospedagem que precisam de resolução continuam no método atual. Não há alteração do método atual de VPKs.
- Wi-Fi precisa permanecer disponível. Não há promessa de download com o console suspenso/desligado. Fechar a Store é suportado; desligar exige reabri-la para recarregar o residente.
- ZIPs sem SHA-256 fornecido reiniciam a parte incompleta após perda de conexão. ZIPs com hash esperado permitem retomada HTTP Range com revalidação do prefixo e do SHA-256 completo.
- Diretórios vazios não são materializados. Arquivos na raiz sem pasta de jogo e múltiplas pastas de jogo são rejeitados.

## Arquitetura e persistência

`WS_BACKGROUND_DATA` permanece **OFF** por padrão. O botão adicional e o cliente só são habilitados na compilação optativa. `WS_BACKGROUND_TEST` usa ID próprio, `ux0:data/WolffsStoreBgTest`, artefatos próprios e desativa a autoatualização da Store de teste.

O cliente grava um pedido no contrato `LP_DATA_MAGIC` / versão 1 em `ux0:data/LiveAreaPlus/data-queue-v1/<token>/request`. O serviço publica `status`; o cliente cancela criando `cancel`. Gravação usa temporário, backup e rename; a limpeza normal de `WS_DL` não alcança a fila compartilhada. `hidden` oculta histórico dispensado na Store.

O mesmo worker serializa VPKs do File Manager e ZIPs da Store. A capacidade extra usa `data-service.ready` / `LPDataService1`; o protocolo anterior `FMBackgroundInstaller9-Async2` permanece compatível. Havendo residente antigo, não se carrega uma segunda instância conflitante.

Fluxo: fila → HTTPS verificado → SHA-256 → varredura do ZIP → extração temporária com CRC → espera do aplicativo em primeiro plano → commit por rename para uma pasta nova → resultado persistido. A prova `.liveareaplus-install` identifica uma ativação concluída caso haja interrupção antes do checkpoint final.

Temporários grandes (`archive.part`, `stage`) são removidos após persistir resultado terminal. Pedidos/resultados pequenos ficam para histórico/recuperação. O serviço não usa PromoterUtil para dados e não cria bolha de jogo.

Campos opcionais do catálogo: `pasta_dados` (nome simples da pasta em `ux0:data`) e `sha256` (64 caracteres hexadecimais minúsculos). Sem pasta declarada, o serviço deriva a pasta única do ZIP. Sem hash declarado, exige TLS e CRC e registra o SHA-256 efetivamente recebido, sem autenticar uma versão específica do conteúdo.

## Verificação realizada

- Compilação ARM da Store com a opção desativada e do VPK de teste com o serviço integrado.
- Compilação ARM do residente sem CRT/heap de aplicativo no SceShell.
- Testes de caminhos protegidos, traversal, nomes inválidos, ZIP truncado/corrompido, symlink, falha de escrita e regressão da extração de VPKs.
- Testes da implementação real de persistência: IO curto, colisão de token, rollback de rename, backup, cancelamento e estado terminal.
- Testes do worker real com adaptadores simulados de rede/arquivos/notificações: queda e retomada Range, reinício sem hash, SHA incorreto, cancelamento antes do commit, destino existente, fila ocupada e recuperação após rename.
- Testes do parser HTTP e do filtro optativo da Store ligado/desligado; três testes existentes de downloads da Store passaram.

**Pendente no aparelho:** instalar o VPK, enviar um ZIP real, fechar a Store e conferir progresso/conclusão na LiveArea. Os testes com adaptadores simulados não comprovam o TLS, a notificação e a convivência com aplicativos reais no Vita.

## Compilação

1. File Manager: `FM_SHARED_DATA_SERVICE=ON`, `FM_LP_SOURCE_DIR` apontando para o checkout LiveAreaPlus. Gerar `bginstaller.suprx-self`.
2. Store: `WS_BACKGROUND_DATA=ON`, `WS_BACKGROUND_TEST=ON`, `WS_BG_HELPER` apontando para esse `bginstaller.suprx`. Saída em `artifacts/background-test/`.
3. Testes host: `python3 <LiveAreaPlus>/tests/run_data_tests.py <LiveAreaPlus> <FileManager> <Store>` num ambiente com GCC/G++, OpenSSL e Python.

Código compartilhado/vendorizado segue os avisos GPL-3.0-or-later do File Manager/LiveAreaPlus; Mbed TLS e miniz preservam suas licenças nos respectivos projetos. Nenhuma dependência de plugin terceiro foi reativada neste ajuste.
