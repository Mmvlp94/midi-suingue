# Meia Noite MIDI Suingue (VST3)

Plugin MIDI da Meia Noite Produções que aplica o balanço (microtempo e acentos) de 8 gêneros brasileiros a qualquer MIDI quantizado em semicolcheias: Samba, Pagode, Bossa Nova, Funk Carioca, Brega Funk, Piseiro, Forró/Baião e Axé.

## Controles

- **Gênero:** escolhe o groove (um ciclo de 2 tempos, 8 semicolcheias).
- **Intensidade:** quanto do atraso do groove é aplicado (0 a 150%).
- **Acentos:** quanto da dinâmica (velocity) do groove é aplicada.
- **Humanizar:** variação aleatória sutil de tempo e velocity.

O efeito só atua com a DAW tocando. Notas fora do grid de semicolcheias passam sem alteração.

## Como usar

O plugin aparece como **instrumento** (não gera som) e envia MIDI para outro instrumento.

- **Reaper:** na mesma trilha, coloque o MIDI Suingue antes do instrumento na cadeia de FX.
- **Ableton Live:** trilha 1 com o MIDI Suingue e o MIDI. Trilha 2 com o instrumento, com "MIDI From" na trilha 1 e "MIDI Suingue".
- **FL Studio:** no MIDI Suingue, defina uma porta de MIDI Output nas configurações do wrapper. No instrumento de destino, use a mesma porta como MIDI Input. Ou use os dois dentro do Patcher.
- **Cubase / Studio One / Bitwig:** use o roteamento de saída MIDI do plugin para a trilha do instrumento.

## Observações

Os grooves são pontos de partida artísticos, para ajustar de ouvido. Os valores ficam em `Source/Grooves.h`.
Código sob AGPLv3, porque usa o JUCE na licença gratuita.
