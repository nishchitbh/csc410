CXX = g++
NVCC = nvcc
CXXFLAGS = -O2 -std=c++17
NVCCFLAGS = -O2 -std=c++17 -arch=sm_89

NUM_THREADS ?= 4
NUM_USERS ?= 8
BATCH_SIZE ?= 64

.PHONY: all baseline queued cuda run clean

all: baseline queued cuda

baseline: server/baseline.cpp
	$(CXX) $(CXXFLAGS) $< -o server/baseline

queued: server/queued.cpp
	$(CXX) $(CXXFLAGS) -pthread \
		-DNUM_THREADS=$(NUM_THREADS) -DNUM_USERS=$(NUM_USERS) \
		$< -o server/queued

cuda: server/cuda.cu
	$(NVCC) $(NVCCFLAGS) -Xcompiler=-pthread \
		-DNUM_USERS=$(NUM_USERS) -DBATCH_SIZE=$(BATCH_SIZE) \
		$< -o server/cuda

run: all
	./server/baseline
	./server/queued
	./server/cuda

clean:
	$(RM) server/baseline server/queued server/cuda
