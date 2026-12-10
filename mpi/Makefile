# Root Makefile for NSDS MPI (run inside WSL2 Ubuntu)
.PHONY: all templates lab1 exam practice clean

all: templates lab1 exam

templates:
	$(MAKE) -C mpi-lab-template

lab1:
	$(MAKE) -C lab/lab1

exam:
	$(MAKE) -C mpi-exam

practice:
	$(MAKE) -C mpi-practice

clean:
	$(MAKE) -C mpi-lab-template clean
	$(MAKE) -C lab/lab1 clean
	$(MAKE) -C mpi-exam clean
	$(MAKE) -C mpi-practice clean
