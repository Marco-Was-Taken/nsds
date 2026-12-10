# MPI Practice Workspace

Workspace dedicato agli esercizi di laboratorio e alla pratica sui temi d'esame degli anni passati di **MPI**.

## Come compilare ed eseguire un file di pratica

Salva il tuo file `.c` in questa cartella (es. `linear_road.c` o `heat_diffusion.c`) ed esegui dalla root del repository:

```powershell
.\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\nome_file.c -NumProcs 4
```

Oppure da WSL2:
```bash
make
mpirun --oversubscribe -np 4 ./bin/nome_file
```
