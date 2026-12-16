# Mini AI Inference Server
### CSC 410 | Nishchit Bhandari
This project simulates an inference server with C++ threads and CUDA. Each run classifies 10000 handwritten digits from the MNIST test set.
## Setup
The Multi-layered perceptron was trained in Tensorflow and the model's weights are exported so that the C++ and CUDA codes can use it.
The required data files are in the `data/` directory. This contains
- `weights.bin`: trained weights and biases for the Neural Network
- `images.bin`: 10000 grayscale test images
- `labels.bin`: correct digit for each image
- `scores.bin`: ten reference scores per image from Python
There are 3 implementation: `baseline.cpp`, `queued.cpp`, and `cuda.cu`
- `baseline.cpp`: This is just a simple inference engine (not an inference server) that runs forward propagation sequentially. There's no parallelization in this code.
- `queued.cpp`: This uses CPP threads to make a producer-consumer queue, where each simulated user thread pushes request in the queue, and each worker thread processes the request from the queue.
- `cuda.cu`: This code utilizes GPU parallelization. It has 128 users and 1 GPU worker thread. The mathematical calculations (including normalization, matrix multiplciation, etc.) in this files are done completely in GPU
## Run the codes
- You can configure the number of worker and user threads in the `Makefile` and run
``` make run```
from your terminal to run all 3 models.
- To time each program separately, compile first and then run each executable.
```
make NUM_THREADS=4 NUM_USERS=128 BATCH_SIZE=64
time ./server/baseline
time ./server/queued
time ./server/cuda
```

