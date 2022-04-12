project('phmap', 'c',
  default_options: ['c_std=gnu99', 'werror=true'])



if get_option('debug')
  add_project_arguments('-DENABLE_DEBUG', language : 'c')
endif

sources = [
  'kv_map.c',
  'ph_map.c',
  'generic_list.c'
]


test_kv_map = executable(
  'kv_tests', 'test/test_kv_map.c',
  include_directories: inc,
  link_with: webd
)

test('test kv map', test_kv_map)

test_ph_map = executable(
  'ph_tests', 'test/test_ph_map.c',
  include_directories: ['./'],
  link_with: webd
)

test('test ph map', test_ph_map)

test_list = executable(
  'list_tests', 'test/test_list.c',
  in

test('test list', test_list)



#test_webd = executable(
#  'tests', 'test/test_webd.c',
#  include_directories: inc,
#  dependencies: dependencies,
#  link_with: webd
#)

#test('test webd', test_webd)


