FROM ubuntu:25.04

RUN apt-get update && apt-get install -y python3 gdb iproute2 iputils-ping

COPY ./bin/satsched /usr/bin/satsched
RUN chmod a+x  /usr/bin/satsched

COPY ./examples/iinit.py /usr/bin/iinit.py
RUN chmod a+x  /usr/bin/iinit.py

COPY ./examples/load /usr/bin/load
RUN chmod a+x  /usr/bin/load

COPY ./injections/custom_func.so /lib/custom_func.so
COPY ./configs/arch.json /etc/arch.json

#CMD ["/usr/bin/satsched", "/etc/arch.json", "/lib/custom_func.so"]
#CMD ["bash"]
CMD ["sleep", "infinity"]
