# DE:
1. Gera-se uma população inicial de soluções com 75% de valores aleatórios e 25% dos valores gerados pela função g(t) do artigo 
2. Para cada indivíduo da população é gerado um vetor mutado seguindo a relação linear Vi = F (Xr2 - Xr3) + Xr1
3. O vetor original é combinado com o mutado utilizado uma taxa de cruzamento CR para gerar um vetor de teste Ui
4. Os p maiores valores de Ui são selecionados e avaliados na função objetivo, se o resultado for melhor que o vetor original o vetor Ui substitui o pai na população
5. Depois de K gerações as M melhores soluções são repassadas como uma sobpopulação inicial para a busca local

# AG:
1. Receber as M melhores soluções do DE.
2. Criar uma população inicial baseada nessas soluções.
3. Avaliar a população inicial.
4. Para cada geração:
   a. Selecionar dois pais por torneio, ranking ou vizinhança controlada.
   b. Realizar cruzamento preservando os hubs comuns.
   c. Completar os hubs faltantes com candidatos dos pais e/ou g(t).
   d. Reparar a solução para garantir exatamente p hubs distintos.
   e. Aplicar mutação com probabilidade definida, trocando hub por não hub.
   f. Avaliar o filho.
   g. Substituir um indivíduo da população, preferencialmente o pior, se o filho for melhor.
   h. Preservar a melhor solução encontrada.
5. Retornar a melhor solução.