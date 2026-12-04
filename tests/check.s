# setup check. Run:  echo 21 | java -jar rars.jar nc check.s
# It must print 42.
    .text
    jal  fn_main          # call main, then exit
    li   a7, 10
    ecall
fn_main:
    li   a7, 5            # read an integer into a0
    ecall
    li   t0, 2
    mul  a0, a0, t0       # double it
    li   a7, 1            # print it
    ecall
    li   a0, 10           # print a newline
    li   a7, 11
    ecall
    ret
