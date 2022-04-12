#include <webd/generic_list.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>

int main() {
  generic_list* list = generic_list_create();
  generic_list_append(list, (void*)0xDEADBEEF);
}
