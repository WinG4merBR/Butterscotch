# Taste

- Prefere mudanças aditivas ao adicionar novos targets/plataformas: preservar o código existente (VM, renderer OpenGL, loop) e isolar o novo alvo atrás de guards/backend próprio, evitando soluções que exijam reescrever o projeto inteiro (ex.: substituir OpenGL por DirectX) e possam quebrar outros targets. Confidence: 0.7
