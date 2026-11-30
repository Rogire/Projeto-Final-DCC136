# DE:
1. Gera-se uma população inicial de soluções com 75% de valores aleatórios e 25% dos valores gerados pela função g(t) do artigo 
2. Para cada indivíduo da população é gerado um vetor mutado seguindo a relação linear Vi = F (Xr2 - Xr3) + Xr1
3. O vetor original é combinado com o mutado utilizado uma taxa de cruzamento CR para gerar um vetor de teste Ui
4. Os p maiores valores de Ui são selecionados e avaliados na função objetivo, se o resultado for melhor que o vetor original o vetor Ui substitui o pai na população
5. Depois de K gerações as M melhores soluções são repassadas como uma sobpopulação inicial para a busca local

# AG:
1. Cria subpopulação entorno da subpopulação inicial vinda do DE 
2. Selecionando pais da mesma vizinhança o cruzamento identifica hubs iguais neles, e os mantém para a próxima geração. Os restantes necessários para completar o total p são escolhidos dentre o retorno da função g(t) utilizada pelo artigo de referência de acordo com um fator alpha
3. É feita uma alteração na solução, trocando um nó hub por um não hub
4. O processo se repete por poucas iterações para intensificar a busca no entorno das melhores soluções
  - São aceitas apenas as soluções que minimizem o valor da função objetivo