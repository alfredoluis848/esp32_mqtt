1) Os 4 sensores estão compartilhando o mesmo clock do arduino, porém utilizando sensores de data diferentes. Confira a numeração, mas pode ser trocada pelos pinos que perferir.

2) Os valores de raw_zero e raw_full continua os mesmos, mas agora são indexados aos 4 sensores ao mesmo tempo pela função (estao iguais pra todos mas podem ser ajustados por sensor)

3) Agora tem a constante span_Kpa que mede a diferença entre os valores de raw_full e raw_zero
Atenção aqui, esse valor de 0.16 foi usado pois foi a diferença das alturas que medimos da ultima vez. Se for usar outra altura pra calibrar tem que tirar esse valor da equação da pressao ( valor = densidade da agua * gravidade * valor da altura maxima, raw_full em mm)


4) Os valores de ssid e senha estão vazios pra se alterar conforme precisar

5) o broker de mqtt utilizado está sendo o mesmo que eu já tinha criado, mas pode ser alterado por outro de preferência posteriormente. Escolhi esse pois era possível criar um tópico em nuvem sem a necessidade de uma máquina ou virtual ficar rodando esse tópico pra sempre. Ele utiliza certificação TLS, mas o certificado usado no código é válido e funcional pra qualquer máquina que utilizá-lo

6) Agora tem a função rawToAluraMM que converte os valores crus de medição em valores em mm

7) Os valores vão ser mostrados no monitor serial, mas se quiser acessar pelo topico mqtt, pode instalar o mqttx no pc , criar nova conexão com o nome barragem-monitoramento
usar o mesmo username e senha que estao no codigo e fazer conexão
os valores serão mostrados de cada sensor por tópico

8) o node-red estava pronto pra apenas um sensor, provavelmente nao funcionará da forma que esta pra 4, mas será trabalhado
