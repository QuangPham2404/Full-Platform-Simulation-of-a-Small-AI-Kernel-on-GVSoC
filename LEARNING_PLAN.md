# Learning Plan

The purpose of this learning plan is to build the foundational knowledge required for the URECA project, with an emphasis on understanding AI computations from a computer architecture and hardware–software co-design perspective.

## Software

### Learning objective

Understand the computational building blocks of Transformer-based LLMs, particularly linear layers and attention blocks, rather than focusing on language processing or model training. Begin with neural network fundamentals before progressing to Transformer inference.

### Learning roadmap

| Topic | Knowledge to acquire | Learning objective |
| --- | --- | --- |
| 1. Neural network fundamentals | Neurons, weights, biases, linear layers, activation functions, forward propagation and multilayer perceptrons (MLPs). | Understand why neural networks involve matrix multiplication. |
| 2. Minimal LLM fundamentals | Tokens, embeddings, hidden dimensions, sequence length, Transformer layer structure, prefill and decoding. | Understand what the tensors represent and where their dimensions come from. |
| 3. Attention mechanisms | Query, key and value; scaled dot-product attention; softmax; causal masking; multi-head attention (MHA); grouped-query attention (GQA). | Understand the mathematics and data flow of an attention block. |
| 4. Computational characteristics | Tensor shapes, memory requirements, GEMV vs. GEMM, floating-point operation counts, computational complexity, data dependencies and parallelism. | Understand the workloads from a computer architecture perspective. |

### Learning priorities

| Priority | Topics |
| --- | --- |
| Essential | Linear layers, attention mathematics, tensor dimensions and data flow, forward propagation, prefill and decoding. |
| Understand | Activation functions, normalization, positional embeddings (including RoPE). |
| Basic intuition | Tokenization. |
| Defer | Backpropagation, gradient descent, loss functions, training and fine-tuning. |
| Outside current scope | Reinforcement learning. |

### Learning resources

| Resource | Focus |
| --- | --- |
| [3Blue1Brown — But what is a neural network?](https://www.youtube.com/watch?v=aircAruvnKk) | Neurons, weights, biases and layers. |
| [3Blue1Brown — Transformers, the tech behind LLMs](https://www.youtube.com/watch?v=wjZofJX0v4M) | Embeddings, hidden dimensions and Transformer architecture. |
| [3Blue1Brown — Attention in Transformers, visually explained](https://www.youtube.com/watch?v=eMlx5fFNoYc) | Attention mechanism and intuition. |
| [MobileLLM paper](https://arxiv.org/abs/2402.14905) | MobileLLM architectural innovations and their implications for the target workloads. |
| [MobileLLM implementation](https://github.com/facebookresearch/mobilellm/blob/main/utils/modeling_llama.py) | Reference implementation of linear projections, attention and Transformer layers. |
| [MobileLLM-125M configuration](https://github.com/facebookresearch/mobilellm/blob/main/configs/125M/config.json) | Representative model dimensions and architectural parameters. |

### Hardware–software co-design learning framework

For each operation, consider:

1. **Mathematics:** What equation is evaluated?
2. **Dimensions:** What are the input and output tensor shapes?
3. **Computation:** How many arithmetic operations are required?
4. **Memory:** What data must be stored, accessed and transferred?
5. **Parallelism:** Which computations can execute independently?

The intended outcome is sufficient understanding to define representative MobileLLM-style linear-layer and attention-block workloads before implementing them in C.

## Porting

To be updated as the project progresses.

## Hardware

To be updated as the project progresses.
