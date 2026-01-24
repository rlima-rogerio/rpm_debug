function data_64bit = unwrap_32bit_fast(data_32bit)
    % Versão vetorizada mais rápida
    % data_32bit: vetor de uint32
    
    % Converter para double para cálculos (preserva precisão até 2^53)
    data_double = double(data_32bit);
    
    % Calcular diferenças
    diff_data = diff(data_double);
    
    % Ajustar diferenças maiores que 2^31 (assume wraparound negativo)
    wrap_adjust = 2^32 * cumsum([0; diff_data < -2^31]);
    
    % Ajustar diferenças menores que -2^31 (assume wraparound positivo)
    wrap_adjust = wrap_adjust - 2^32 * cumsum([0; diff_data > 2^31]);
    
    % Aplicar correção
    data_64bit = data_double(1) + [0; cumsum(diff_data)] + wrap_adjust;
    
    % Converter para uint64 se necessário
%     data_64bit = uint64(data_64bit);
end